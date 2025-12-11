## STONKFISH

## Project Members
- Alexis PORCHEROT
- Filippo Antonio CADORIN
- Gergo NAGY
- Parth CHAVAN

## How it Works

*   **Hybrid Board**: We store the board in two ways. An array (`sq[64]`) tells us what piece is on a square instantly. Bitboards tell us where all pieces of a type are, allowing us to calculate moves for the whole board at once.
*   **Hardware Acceleration**: We use modern CPU instructions (BMI2/PEXT) to calculate queen, rook and bishop moves in a single step from the bitboard, improving performance massively.
*   **Instant Evaluation**: We don't recalculate the score from scratch. When a piece moves, we just update the running score (+/- piece value). This makes evaluation O(1) and speeds up the engine by ~60x.
*   **Smart Search**: We use standard Alpha-Beta pruning to filter out bad moves. We prioritize "Killer Moves" (moves that worked recently) and capturing high-value pieces (MVVLVA) to find the checkmate faster.
