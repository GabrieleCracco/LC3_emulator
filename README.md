add1:
0001 xxx xxx 000 xxx
add2:
0001 xxx xxx 1 xxxxx

and1:
0101 xxx xxx 000 xxx
and2:
0101 xxx xxx 1 xxxxx

ld:
0010 xxx xxxxxxxxx
     DR1  OFFSET9

ldi:
ldr:

lea:
1110 xxx xxxxxxxxx
     DR1  OFFSET9

jmp:
1100 000 xxx 000000
         BASER

br:
0000 xxx xxxxxxxxx
     NZP  OFFSET9

trap:
1111 0000 xxxxxxxx

tgetc 	    0x20 	0 	Reads a character (char) from the keyboard that get copied in R0
tout 	    0x21 	1 	Writes the character (char) from R0 to the console.
tputs 	    0x22 	2 	Writes a string of characters to the console. As a rule, the characters are kept in a contiguous memory location, one char per memory location. Starting with the address specified in R0. If 0x0000 is encountered, printing stops.
tin 	    0x23 	3 	Reads a character (char) from the keyboard, and it gets copied in R0. Afterward, the char is printed on the console.
tputsp 	    0x24 	4 	Not implemented. This trap is used to store 2 characters per memory location instead of 1. Otherwise, it works like tputs. It’s left out as an exercise.
thalt 	    0x25 	5 	Halts execution of the program. The VM stops.
tinu16 	    0x26 	6 	Reads a uint16_t from the keyboard and stores it in R0.
toutu16 	0x27 	7 	Writes the uint16_t found inside R0.