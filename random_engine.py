import chess
import random
import subprocess
from pathlib import Path

ENGINE_PATH = "./build/stonkfish"
HISTORY_FILE = Path("history.txt")
OUT_FILE = Path("out.txt")

ENGINE_PLAYS_WHITE = True
NUM_GAMES = 10


def run_engine():
    subprocess.run(
        [ENGINE_PATH, "-H", str(HISTORY_FILE), "-m", str(OUT_FILE)],
        check=True
    )

    move = OUT_FILE.read_text().strip()
    if not move:
        raise RuntimeError("Engine did not write a move to out.txt")

    return move


def write_history(moves):
    HISTORY_FILE.write_text("\n".join(moves) + ("\n" if moves else ""))


def random_move(board):
    return random.choice([m.uci() for m in board.legal_moves])


def play_one_game(game_number):
    board = chess.Board()
    moves = []
    engine_move_count = 0

    HISTORY_FILE.write_text("")
    OUT_FILE.write_text("")

    while not board.is_game_over():
        is_engine_turn = (board.turn == chess.WHITE and ENGINE_PLAYS_WHITE) or \
                         (board.turn == chess.BLACK and not ENGINE_PLAYS_WHITE)

        if is_engine_turn:
            write_history(moves)
            move_uci = run_engine()
            engine_move_count += 1
        else:
            move_uci = random_move(board)

        move = chess.Move.from_uci(move_uci)

        if move not in board.legal_moves:
            raise RuntimeError(f"Illegal move: {move_uci}")

        board.push(move)
        moves.append(move_uci)

    # Print only final results
    print(f"\n===== GAME {game_number} =====")
    print(board)
    print(f"Result: {board.result()}")
    print(f"Engine moves played: {engine_move_count}")
    print(f"Total plies: {len(moves)}")

    return board.result(), engine_move_count


def main():
    results = {"1-0": 0, "0-1": 0, "1/2-1/2": 0}

    for i in range(1, NUM_GAMES + 1):
        result, _ = play_one_game(i)
        results[result] += 1

    print("\n===== SUMMARY =====")
    for k, v in results.items():
        print(f"{k}: {v}")


if __name__ == "__main__":
    main()
