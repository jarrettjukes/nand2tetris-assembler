@echo off

if not exist ..\build mkdir ..\build
pushd ..\build
del *.pdb
del *.exe
cl ..\code\main.c -nologo -Fehack_asm.exe -Z7 -link -incremental:no -opt:ref
popd
