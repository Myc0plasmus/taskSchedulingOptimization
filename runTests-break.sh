#!/bin/bash

OUTPUT="results-break.csv"

echo "exact_Lmax,exact_time,heuristic_Lmax,heuristic_time,break" > "$OUTPUT"

for break in {1..10}; do
    DIR="tests/break${break}"
	echo "Running tests for instances with ${break} break:"

    for i in {0..49}; do
        FILE="${DIR}/instance_${i}.txt"
		echo "\tRunning tests for instance ${i}: starting ..."

        if [[ ! -f "$FILE" ]]; then
            echo "Skipping missing file: $FILE"
            continue
        fi

		printf "\r\t\tRunning exact test for instance_%d.txt: in progress..." "$i"
        EXACT_OUT=$(./exactAlgorithm "$FILE")
		printf "\r\t\tRunning exact test for instance_%d.txt: finished      \n" "$i"

		printf "\r\t\tRunning heuristic test for instance_%d.txt: in progress..." "$i"
        HEUR_OUT=$(./heuristicAlgorithm "$FILE")
		printf "\r\t\tRunning heuristic test for instance_%d.txt: finished      \n" "$i"

		EXACT_LMAX=$(echo "$EXACT_OUT" | grep "^Lmax:" | awk '{print $2}')
		EXACT_TIME=$(echo "$EXACT_OUT" | grep "^Czas:" | awk '{print $2}')

		HEUR_LMAX=$(echo "$HEUR_OUT" | grep "^Lmax:" | awk '{print $2}')
		HEUR_TIME=$(echo "$HEUR_OUT" | grep "^Czas:" | awk '{print $2}')

        echo "${EXACT_LMAX},${EXACT_TIME},${HEUR_LMAX},${HEUR_TIME},${break}" >> "$OUTPUT"
		echo "\tRunning tests for instance ${i}: finished\n"
    done
done

echo "Results written to $OUTPUT"
