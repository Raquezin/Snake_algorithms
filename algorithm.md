# LONGEST PATH

## Step 1: Define a Method to Find Longest Subpath

Create a helper approach to find the longest simple path between two points (vi and vi+1) using backtracking or DFS recursion:

- Start recursion from vi with an empty visited set (except marking vi as visited).
- At each step, explore valid neighbors: those within grid bounds, not marked as 1 on the grid (obstacles/snake body), not in the forbidden set (other current path points except vi and vi+1), and not already visited in this recursion.
- If the neighbor is vi+1, update the maximum length and record the path if it's longer than previously found.
- Recurse deeper, marking visited, then backtrack by unmarking.
- Allow the destination (vi+1) even if it's the apple (2).
- Track the path during recursion to reconstruct the longest one when updated.

## Step 2: Iterative Extension Loop

Enter a loop that repeats until no further extensions occur in a full pass:

- Initialize a flag to track if any extension happened in this iteration.
- Iterate over each consecutive pair in the current path (from start to end-1).
- For each pair (vi, vi+1):
  - Define forbidden nodes as all points in the current path except vi and vi+1.
  - Use the helper to find the longest simple subpath from vi to vi+1, avoiding forbidden nodes and grid obstacles (1's).
  - If this subpath has more nodes than the original segment (i.e., longer than 2 nodes), replace the segment by inserting the internal nodes of the subpath between vi and vi+1 in the path array, update the path length, set the change flag to true, and break out of the pair iteration (to restart the full loop with the updated path).
- If the flag indicates a change after the iteration, continue the loop; otherwise, exit.

## Step 3: Finalize the Path

Once no more extensions are possible, the updated path array in the state represents the heuristically longest path from head to apple. This can then be used in place of the shortest path for snake movement decisions.
