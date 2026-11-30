main:main.cpp
	c++ main.cpp -Iinclude -lX11 -lm ./lib/libraylib.a -o main
	./main lab

win:main.cpp
	x86_64-w64-mingw32-g++ main.cpp -Iwinclude -Llib -lgdi32 -lwinmm -lm ./lib/libraylibdll.a -o main
