#!/bin/bash
set -euo pipefail

> history.txt

echo "Starting game: my_bot (White) vs random_bot (Black)"
echo ""

for move_num in {1..200}; do
    > move.txt

    if [ $((move_num % 2)) -eq 1 ]; then
        player="my_bot"
        ./my_bot -H history.txt -m move.txt
    else
        player="random_bot"
        ./random_bot -H history.txt -m move.txt
    fi

    move=$(<move.txt)

    if [ "$move" = "(none)" ]; then
        echo "Game over after $move_num moves!"
        echo ""
        echo "Final position history:"
        cat history.txt
        exit 0
    fi

    echo "Move $move_num ($player): $move"
    echo "$move" >> history.txt
done

echo ""
echo "Game reached 200 moves without conclusion"
echo "Final history:"
cat history.txt