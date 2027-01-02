#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include "common.h"
#include <algorithm>
#include <filesystem>
#include <future>
#include <list>

namespace {
using namespace std;
namespace fs=std::filesystem;
enum { MAPBOX=101, MODE, SOLVE, RESET, FIRST };
constexpr COLORREF paints[]={RGB(255,146,126),RGB(108,212,167),RGB(121,178,255),RGB(255,215,104)};
Map m{};
vector<int> colour;
vector<string> paths;
HWND maps,mode,solve;
int brush=0, tile=1;
bool cheap=false;
string message;
Result result;
size_t frame=0;
// A reset discards the old job's output without blocking the message loop.
struct Job { unsigned generation; future<Result> pending; };
list<Job> jobs;
unsigned generation=0;
bool busy=false;

void reset(HWND w,bool reload=false){
    ++generation;
    busy=false;
    result={};
    frame=0;
    cheap=SendMessage(mode,CB_GETCURSEL,0,0)==1;
    if(reload){
        m={};
        try {
            int index=int(SendMessage(maps,CB_GETCURSEL,0,0));
            auto next=loadMap(paths.at(index));
            if(next.width>0 && next.height>0 && next.regions>0){
                tile=min(600/next.width,440/next.height);
                if(tile>0) m=move(next);
            }
        } catch(...) {}
    }
    colour=cheap ? vector<int>(m.regions,-1) : m.fixed;
    message=m.regions ? "Click to paint, right-click to erase. * means locked."
                      : "Could not load map. Check maps/ for .txt or .map files.";
    EnableWindow(solve,m.regions && jobs.empty());
    InvalidateRect(w,nullptr,FALSE);
}

void tick(HWND w){
    for(auto it=jobs.begin();it!=jobs.end();){
        if(it->pending.wait_for(chrono::seconds(0))!=future_status::ready){ ++it; continue; }
        if(it->generation==generation){
            try { result=it->pending.get(); }
            catch(...) { message="Solver error"; busy=false; }
        }
        it=jobs.erase(it);
        if(!busy) EnableWindow(solve,m.regions>0);
    }
    if(!busy || !jobs.empty()) return;
    if(!cheap && frame<result.steps.size()){
        Step s=result.steps[frame++];
        colour[s.region]=s.colour;
        message=string(s.colour<0?"Undo region ":"Paint region ")+to_string(s.region);
    } else {
        if(result.solved) colour=result.colour;
        else colour=cheap ? vector<int>(m.regions,-1) : m.fixed;
        message=string(result.solved?"Solved":"No solution")+"   |   Assignments tried "+to_string(result.nodes);
        busy=false;
        EnableWindow(solve,TRUE);
    }
    InvalidateRect(w,nullptr,FALSE);
}

void paint(HDC dc){
    auto box=[&](int x,int y,int width,int height,COLORREF c){
        RECT rect{x,y,x+width,y+height};
        SetDCBrushColor(dc,c);
        FillRect(dc,&rect,(HBRUSH)GetStockObject(DC_BRUSH));
    };
    auto label=[&](int x,int y,string s){TextOutA(dc,x,y,s.c_str(),int(s.size()));};
    COLORREF ink=RGB(24,42,64);
    box(0,0,880,580,RGB(241,245,250));
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,ink);
    auto old=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
    label(24,26,"MAP COLOURING");
    label(184,26,"Map");
    label(448,26,"Mode");
    label(660,78,"COLOUR  /  PRICE PER CELL");
    for(int i=0;i<4;i++){
        int y=110+46*i;
        if(i==brush) box(650,y,5,34,ink);
        box(660,y,34,34,paints[i]);
        label(832,y+10,to_string(PRICE[i]));
    }
    vector<bool> bad(m.regions),seen(m.regions);
    long long cost=0;
    int conflicts=0,filled=0;
    for(int a=0;a<m.regions;a++) if(colour[a]>=0){
        ++filled;
        cost+=1LL*m.area[a]*PRICE[colour[a]];
        for(int b:m.adj[a]) if(a<b && colour[a]==colour[b]){
            bad[a]=bad[b]=true;
            ++conflicts;
        }
    }
    label(660,320,"Cost        "+to_string(cost));
    label(660,350,"Conflicts    "+to_string(conflicts));
    if(m.regions && filled==m.regions && !conflicts && !busy)
        label(660,380,cheap?"Valid colouring":"Puzzle complete!");
    label(24,540,message);
    auto& g=m.cell;
    for(int r=0;r<m.height;r++) for(int c=0;c<m.width;c++){
        int a=g[r][c],x=24+c*tile,y=76+r*tile;
        box(x,y,tile,tile,colour[a]<0?RGB(255,255,255):paints[colour[a]]);
        // Draw only outer edges so cells of the same region merge.
        int t=min(tile,bad[a]?4:1);
        COLORREF line=bad[a]?RGB(206,0,32):ink;
        if(!r || g[r-1][c]!=a) box(x,y,tile,t,line);
        if(!c || g[r][c-1]!=a) box(x,y,t,tile,line);
        if(r+1==m.height || g[r+1][c]!=a) box(x,y+tile-t,tile,t,line);
        if(c+1==m.width || g[r][c+1]!=a) box(x+tile-t,y,t,tile,line);
        if(!seen[a] && tile>=24){
            seen[a]=true;
            label(x+4,y+4,to_string(a)+(!cheap && m.fixed[a]>=0?"*":""));
        }
    }
    SelectObject(dc,old);
}

void init(HWND w){
    auto add=[&](const char* type,const char* text,int id,int x,int y,int width,int height,DWORD style=0){
        HWND h=CreateWindowExA(0,type,text,WS_CHILD|WS_VISIBLE|style,x,y,width,height,w,
                               (HMENU)(INT_PTR)id,GetModuleHandle(nullptr),nullptr);
        SendMessage(h,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);
        return h;
    };
    maps=add("COMBOBOX","",MAPBOX,220,22,200,220,CBS_DROPDOWNLIST);
    mode=add("COMBOBOX","",MODE,496,22,160,160,CBS_DROPDOWNLIST);
    for(auto s:{"Puzzle","Cheapest"}) SendMessageA(mode,CB_ADDSTRING,0,(LPARAM)s);
    SendMessage(mode,CB_SETCURSEL,0,0);
    int i=0;
    for(auto s:{"Coral","Mint","Blue","Gold"}){
        add("BUTTON",s,FIRST+i,704,110+46*i,110,34);
        ++i;
    }
    solve=add("BUTTON","Solve",SOLVE,660,422,186,40);
    add("BUTTON","Reset",RESET,660,474,186,40);
    for(auto dir:{"maps","../maps","src/maps"}){
        error_code ec;
        for(auto& f:fs::directory_iterator(dir,ec)){
            auto p=f.path();
            if(f.is_regular_file(ec) && (p.extension()==".txt" || p.extension()==".map"))
                paths.push_back(p.string());
        }
        if(!paths.empty()) break;
    }
    sort(paths.begin(),paths.end());
    for(auto& path:paths) SendMessageA(maps,CB_ADDSTRING,0,(LPARAM)path.c_str());
    SendMessage(maps,CB_SETCURSEL,0,0);
    reset(w,true);
}

LRESULT CALLBACK windowProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:
        init(w);
        return SetTimer(w,1,100,nullptr)?0:-1;
    case WM_COMMAND:{
        int id=LOWORD(wp);
        if((id==MAPBOX || id==MODE) && HIWORD(wp)==CBN_SELCHANGE)
            reset(w,id==MAPBOX);
        if(id==RESET) reset(w);
        if(id>=FIRST && id<FIRST+4) brush=id-FIRST;
        if(id==SOLVE && m.regions && !busy && jobs.empty()){
            reset(w);
            try {
                jobs.push_back({generation,async(launch::async,[input=m,opt=cheap]{
                    return opt?solveCheapest(input,true):solveBacktracking(input);
                })});
                busy=true;
                EnableWindow(solve,FALSE);
                message="Searching...";
            } catch(...) { message="Could not start solver."; }
        }
        InvalidateRect(w,nullptr,FALSE);
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:{
        int x=GET_X_LPARAM(lp)-24,y=GET_Y_LPARAM(lp)-76;
        if(busy || x<0 || y<0 || x>=tile*m.width || y>=tile*m.height) return 0;
        int a=m.cell[y/tile][x/tile];
        if(!cheap && m.fixed[a]>=0) message="This region is locked.";
        else {
            colour[a]=msg==WM_RBUTTONDOWN?-1:brush;
            message="Red outlines mark conflicts. Right-click to erase.";
        }
        InvalidateRect(w,nullptr,FALSE);
        return 0;
    }
    case WM_TIMER: tick(w); return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(w,&ps);
        paint(dc);
        EndPaint(w,&ps);
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(w,msg,wp,lp);
}
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR,int show){
    WNDCLASSA wc{};
    wc.lpfnWndProc=windowProc;
    wc.hInstance=instance;
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.lpszClassName="MapColouring";
    if(!RegisterClassA(&wc)) return 1;
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    RECT rect{0,0,880,580};
    AdjustWindowRect(&rect,style,FALSE);
    HWND w=CreateWindowA(wc.lpszClassName,"Map Colouring",style,CW_USEDEFAULT,CW_USEDEFAULT,
                         rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
    if(!w) return 1;
    ShowWindow(w,show);
    MSG msg{};
    while(GetMessage(&msg,nullptr,0,0)>0){
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
