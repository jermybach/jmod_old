
C_SRCS=$(wildcard src/*.c)
C_OBJS=$(addprefix .obj/, $(notdir $(C_SRCS:.c=.obj)))

# Its just all around easier to make all the rules seperate per each platform
# note that windows needs GNU make in path, as well as visual studio native tools command prompt paths setup.
#
# To add another platform, the jist is simple: compile all files in SRC with include directories for glew, sdl2, opengl visible,
# link them all, and link glew staticly, sdl2, opengl, etc etc
ifeq ($(OS), Windows_NT)

.PHONY: wadpacker test all archive

.obj/%.obj: src/%.c
	CL /O2 /DGLEW_STATIC /I ext\\include /I $(VULKAN_SDK)\\Third-Party\\Include /I $(VULKAN_SDK)\\Include /c /Fo$@ $^
all: $(C_OBJS)
	LINK $(C_OBJS) /OUT:game/jeremysmod.exe glew32s.lib SDL2.lib Vulkan-1.lib OpenGL32.lib /LIBPATH:$(VULKAN_SDK)\\Lib /LIBPATH:$(VULKAN_SDK)\\Third-Party\\Bin /LIBPATH:ext\\lib


wadpacker:
	CL /std:c++17 /Fo.obj\\ /Fegame\\ /D__WAD_PACKER__ tools/wadpacker.cpp src/w_wad.c

archive:
	game\\wadpacker.exe -o game\\contentpack001.jwad .\\contentpack001\\

test: archive all
	game/jeremysmod.exe

qjmodder:
	C:\\Qt\\5.12.0\\msvc2017_64\\bin\\moc.exe -o tools/Qjmodder/moc.cpp ./tools/Qjmodder/mainwindow.h
	C:\\Qt\\5.12.0\\msvc2017_64\\bin\\uic.exe -o tools/Qjmodder/ui_mainwindow.h ./tools/Qjmodder/mainwindow.ui
	CL /std:c++17 /Fo.obj\\ /Fegame\\qjmodder.exe /D__QJMODDER__ \
tools/Qjmodder/*.cpp \
/I C:\\Qt\\5.12.0\\msvc2017_64\\include\\ \
/I C:\\Qt\\5.12.0\\msvc2017_64\\include\\QtWidgets \
/I C:\\Qt\\5.12.0\\msvc2017_64\\include\\QtCore \
/I C:\\Qt\\5.12.0\\msvc2017_64\\include\\QtGui \
/link /LIBPATH:C:\\Qt\\5.12.0\\msvc2017_64\\lib \
Qt5Widgets.lib Qt5Core.lib Qt5Gui.lib Qt5Qml.lib

clean:
	del /f .\.obj\*.obj

cs:
	@echo Building C# Library
	netcore\\dotnet.exe build jmbind -c Release -o ..\\game\\

endif
