@echo off

if not exist ..\build mkdir ..\build
pushd ..\build
cl ..\code\main.c -nologo -Feasm.exe -Z7 -link -incremental:no -opt:ref
popd
