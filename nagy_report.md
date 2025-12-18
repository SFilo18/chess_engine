Week 1:
-created basic repo structure
-implemented movegen and eval based on simple material gain
-orchestrated the functions in main
-fixed bugs and got a working engine

Week 2:
-implemented castling into movegen and gave it proper validation (forgot to commit here)

Week 3:
-started PEXT/PDEP bitboard board representation (depth 2->3)
-efficient implementation of sliding attacks with attack tables
-finished hyprid board (bitboard (for sliding attacks) + 64 square array (for piece locations))
-added move ordering to improve search performance (depth 3->5)
-lookup tables for array board representation improvement
-incremental evaluation improved (depth 5->7)

Week 4:
-audited the system for illegal moves
-fixed illegal en passant and king capturing moves
-fixed timeout issues
-fixed ignoring checks