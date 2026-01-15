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


def get_winner(result, engine_plays_white):
    if result == "1-0":
        return "STONKFISH WINS!" if engine_plays_white else "RANDOM WINS!"
    elif result == "0-1":
        return "RANDOM WINS!" if engine_plays_white else "STONKFISH WINS!"
    else:
        return "DRAW!"


def play_one_game(game_number):
    print(f"\n===== GAME {game_number} =====\n")
    
    board = chess.Board()
    moves = []
    engine_move_count = 0
    move_number = 1

    HISTORY_FILE.write_text("")
    OUT_FILE.write_text("")

    while not board.is_game_over():
        is_engine_turn = (board.turn == chess.WHITE and ENGINE_PLAYS_WHITE) or \
                         (board.turn == chess.BLACK and not ENGINE_PLAYS_WHITE)

        if is_engine_turn:
            write_history(moves)
            move_uci = run_engine()
            engine_move_count += 1
            print(f"{move_number}. stonkfish: {move_uci}")
        else:
            move_uci = random_move(board)
            print(f"{move_number}. random:    {move_uci}")

        move = chess.Move.from_uci(move_uci)

        if move not in board.legal_moves:
            raise RuntimeError(f"Illegal move: {move_uci}")

        board.push(move)
        moves.append(move_uci)
        
        # Increment move number after Black's move
        if board.turn == chess.WHITE:
            move_number += 1

    # Get result and winner
    result = board.result()
    winner = get_winner(result, ENGINE_PLAYS_WHITE)
    
    # Print final results
    print(f"\n{board}")
    print(f"\nResult: {result}")
    print(f">>> {winner} <<<")
    print(f"Engine moves played: {engine_move_count}")
    print(f"Total plies: {len(moves)}")

    return result, engine_move_count


def main():
    results = {"1-0": 0, "0-1": 0, "1/2-1/2": 0}
    stonkfish_wins = 0
    random_wins = 0
    draws = 0

    for i in range(1, NUM_GAMES + 1):
        result, _ = play_one_game(i)
        results[result] += 1
        
        if (result == "1-0" and ENGINE_PLAYS_WHITE) or (result == "0-1" and not ENGINE_PLAYS_WHITE):
            stonkfish_wins += 1
        elif result == "1/2-1/2":
            draws += 1
        else:
            random_wins += 1

    print("\n" + "=" * 40)
    print("           FINAL SUMMARY")
    print("=" * 40)
    print(f"Stonkfish wins: {stonkfish_wins}")
    print(f"Random wins:    {random_wins}")
    print(f"Draws:          {draws}")
    print("=" * 40)
    
    if stonkfish_wins == NUM_GAMES:
        print(">>> PERFECT SCORE! STONKFISH DOMINATES! <<<")
    elif stonkfish_wins > random_wins:
        print(">>> STONKFISH WINS THE MATCH! <<<")
    elif random_wins > stonkfish_wins:
        print(">>> RANDOM WINS THE MATCH! <<<")
    else:
        print(">>> MATCH TIED! <<<")


if __name__ == "__main__":
    main()
