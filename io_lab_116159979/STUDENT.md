# File descriptor puzzle

You are given a C source file named `<number>_assignment.c` and a `Makefile`.  
Your task is to understand the program and create a plain ASCII text file that
makes it write exactly the six bytes `hello!` to `output.txt`, with no final newline.

You can run the program
with the provided empty input file and use the printouts to trace back how
your version of the program interacts with each file descriptor,
or for further detail you can choose to read the source code.

Do not modify the supplied C source. The constants at the top of your file
are already set for your assignment; use those values in your analysis.

You can build and run the file with

```sh
make
./123456789_assignment empty.txt
```

The program prints each `open`, `dup2`, `fork`, `read`, `write`, and `lseek`
call to stderr. Setup calls come first.

The `child:` lines then finish before
the same calls run again as `parent:`. Use that trace, including the read,
whose byte count is `READ_BLOCK`, to build an input file that
makes those calls write `hello!`.

Submit your `input.txt`
