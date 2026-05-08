
# Laboratory Research Problem 04 (LRP04)
This program creates an open socket for sending and receiving data. It reads from the command line the port number to open and listen to. Also, it reads
from a configuration file a list of IP addresses and corresponding ports to communicate to. The program is ran in 
several instances of the program over several terminals. If the instances of your program are
ran on the same PC, then that PC's IP address is in the configuration file, and each instance is opened and listens to different ports. If the instances  are ran on different PCs,
then the IP addresses of these PCs are put in the configuration file together with a specific port.
The master creates a matrix A and distribute the corresponding submatrices
to the slaves.




## How to run:
Open your bash terminal.

Navigate to the directory containing the source code.

Compile the program using the following command:
gcc BILLONES_PG_code.c -o app -lpthreads

Edit the config.txt file with the first row having the number of slaves, and the rest of the rows containing the slaves' ip address and ports

Run the program by typing this on your bash terminal:
./run.sh
Then press enter

or open t + 1 terminals and on each type ./a.out <n> <port> <s>
for example ./a.out 4000 8081 1 for a slave
./a.out 4000 8080 0 for the master



**Tech used:** C



# cmsc180exer5
