# hoihoi tests

Put this folder at the root of the project (next to `build/`).

    ./run.sh                 # behavior and error tests
    ./run.sh sub             # only the tests containing "sub"
    ./fuzz.sh all 500        # fuzzing (the printed seed lets you replay a run)
    ./fuzz.sh sets 500 1234  # replay with seed 1234
    ./bench.sh 10            # execution times
    BIN=/other/hoihoi ./run.sh

Neither `*` nor `/` is tested. The expected outputs describe the intended behavior:
fix the `.out` file if one of your rules is different.
