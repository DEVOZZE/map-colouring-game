# Cheapest colouring with branch and bound

Start every region uncoloured, ignoring puzzle clues. Visit regions in ID order.
Try each colour that differs from all assigned neighbours, add its price times
the region area, then undo the assignment after the recursive call. Each legal
assignment counts as one node. Keep the cheapest complete solution found.

## Why pruning is safe

For each remaining region, take the cheapest colour allowed by its assigned
neighbours. Future assignments can only remove options. Even if two adjacent
regions both count the same cheap colour, each estimate is at most the cost
that region will pay in any completion. Adding those estimates to the cost
already paid gives a lower bound.

If the bound reaches the best complete cost, the branch cannot improve it.
If a region has no legal colour, no completion exists. With useBound set to
false, the search skips these look-ahead checks and keeps the same search order
and neighbour checks.

## Test from the repository root

~~~powershell
g++ -std=c++17 -Wall -Wextra src/branch_bound.cpp tests/test_branch_bound.cpp -o test_branch_bound.exe
.\test_branch_bound.exe
~~~

The three-region test checks that both modes ignore conflicting clues, find
cost 23 and agree on the colouring. The two-region test checks that the search
improves its first solution from 14 to 11.
