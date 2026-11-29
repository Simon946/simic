# simic
Your favorite SimiBits compiler. Compile .simi source code files to .ijvm with ease!

The compiler is at an experimental stage. Things can (and most likely will) break at some point. The SimiBits compiler is provided as is. There is no warranty of any kind. Use at your own risk.

It is single pass, meaning that it reads the .simi source code files, then generates ijvm bytecode in one go, without going back. There are no optimizations, everything is a direct translation.

.simi file -> lexer -> tokens -> parser -> basic blocks inside methods -> linker -> .ijvm file


## Integer Java Virtual Machine (IJVM)
More information on wikipedia: https://en.wikipedia.org/wiki/IJVM and VU course material: https://vu-oofp.gitlab.io/website/manual/introduction_to_the_ijvm.html

## SimiBits
SimiBits is a C-like language to program the IJVM. See the programming guide.


![image](simibits_logo.png)
