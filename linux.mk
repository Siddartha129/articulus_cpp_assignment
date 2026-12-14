# Optional build on Linux (the assignment itself targets Visual Studio on Windows).
# Run from the repository root:
#   make -f Tools/linux.mk test      builds and runs the console tests of the geometry code (needs only g++)
#   make -f Tools/linux.mk problem1  builds the Problem 1 application (needs freeglut: libglut-dev / freeglut3-dev)
#   make -f Tools/linux.mk problem2  builds the Problem 2 application
#
# The applications include "glut.h". On Linux a small shim header maps it to <GL/glut.h>.

BUILD    ?= build
CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -O2
SHIM     := -ITools/linux_glut_shim
GL_LIBS  := -lglut -lGLU -lGL

GEOMETRY := Common/GeometryUtils.cpp Common/GridModel.cpp Common/GridLayout.cpp \
            Common/CircleRasterizer.cpp Common/LinearSolver.cpp Common/CircleFitter.cpp

.PHONY: test problem1 problem2 clean

test: $(BUILD)/geometry_tests
	$(BUILD)/geometry_tests

$(BUILD)/geometry_tests: Tests/GeometryTests.cpp $(GEOMETRY) $(wildcard Common/*.h)
	mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< $(GEOMETRY) -o $@

problem1: $(BUILD)/problem1
$(BUILD)/problem1: $(wildcard Problem1_CircleRasterization/*.cpp) $(wildcard Problem1_CircleRasterization/*.h) \
                Common/Canvas.cpp $(GEOMETRY) $(wildcard Common/*.h)
	mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -ICommon $(SHIM) Problem1_CircleRasterization/main.cpp \
	    Problem1_CircleRasterization/MyCanvas.cpp Common/Canvas.cpp $(GEOMETRY) $(GL_LIBS) -o $@

problem2: $(BUILD)/problem2
$(BUILD)/problem2: $(wildcard Problem2_BestFitCircle/*.cpp) $(wildcard Problem2_BestFitCircle/*.h) \
                Common/Canvas.cpp $(GEOMETRY) $(wildcard Common/*.h)
	mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -ICommon $(SHIM) Problem2_BestFitCircle/main.cpp \
	    Problem2_BestFitCircle/MyCanvas.cpp Common/Canvas.cpp $(GEOMETRY) $(GL_LIBS) -o $@

clean:
	rm -rf $(BUILD)
