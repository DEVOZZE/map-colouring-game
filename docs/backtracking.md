# Backtracking (puzzle mode)

## Method
1. Start from the pre-coloured regions. If two of them clash, stop: there is no solution.
2. Pick the uncoloured region with the fewest allowed colours. Break ties by most neighbours.
3. Try each allowed colour and recurse.
4. If the recursion fails, undo the colour and try the next one.
5. If no colour works, return to the previous region.

`nodes` counts every colour placed. Colours rejected by the neighbour check are not counted.
`steps` records every placement, and every undo as colour `-1`.

## Worst-case complexity
Let `n` = regions, `E` = neighbour pairs and `u` = regions that are not pre-coloured.

- Each of the `u` regions has at most 4 choices, so the search places at most
  4 + 4^2 + ... + 4^u colours, which is O(4^u).
- After each placement, choosing the next region checks 4 colours against the
  neighbours of every region: O(n + E).
- **Time: O(4^u x (n + E))**. Regions on a flat map form a planar graph, where
  E <= 3n - 6 for n >= 3, so this becomes O(4^u x n).
- **Memory:** O(n) for colours and recursion. The recorded steps add up to two
  entries per node, so they are O(4^u) in the worst case.

The neighbour check and region order usually make the search far smaller, but
they do not change the worst-case bound.
