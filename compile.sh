#!/bin/bash

mkdir -p ./build

if [ ! -d "./build/CMakeFiles" ] ; then
   ( cd ./build; cmake cmake .. )
fi

( cd ./build; make ); 

if [ ! $? -eq 0 ]; then
    echo "exit error"; exit;
fi

./build/main; exit

{
while true; do
    {
        echo "-- shell_pid: $$ --"
        ./build/main 2>&1 &
        BIN_PID=$!
        echo "-- bin_pid: $BIN_PID --"
        wait $BIN_PID
        echo "-- exit_code: $? --"
    } | tee -a main.log
done
} &