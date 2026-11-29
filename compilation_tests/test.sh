#!/usr/bin/env bash

CXX_FLAGS="-std=c++23"

script_directory=$(dirname $0)

should_not_compile() {
    # Usage:
    #   should_not_compile <path-to-cpp-file> <number-of-cases>
    # Exits the script with result 1 if the .cpp compiled for any of the cases.

    local cpp_file_path=$1
    local number_of_cases=$2

    echo "================================== $cpp_file_path =================================="

    for i in $(seq 1 $number_of_cases)
    do
        echo "---------------------------------- Case no $i ----------------------------------"
        g++ $CXX_FLAGS -DCASENO=$i $script_directory/$cpp_file_path -o /dev/null

        if [ $? -eq "0" ]
        then
            echo ">> ERROR FOR CASE NO $i"
            echo ">> Expected compilation to fail, but compilation succeeded."
            exit 1
        else
            echo ">> Compilation failed as expected."
        fi
    done

    echo "--------------------------------------------------------------------------------"
    echo ">> Compilation failed for all cases."
}

should_not_compile strong_example.cpp 13
should_not_compile custom.cpp 2
