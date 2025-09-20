To build, run cmake with the scitec folder as the target.
cmake version 4.0.2

From within the scitec directory, run the following two commands:
cmake ./
cmake --build ./

To run the program:
./scitec

There are two sets of outputs, one that uses the velocity calculation that is described
in the problem statement (the assigned version), and one that uses an algorithm that
provides velocities at midpoints between the position measurements that would be exact
for linear acceleration (the improved version).