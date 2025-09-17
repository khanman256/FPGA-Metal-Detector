The code in this document interfaces with a Basys 3 FPGA board. The measure_voltage_swing_coil# functions return the voltage of the copper coils detecting a metal. 
There is a built-in strength meter that will read how close a metal is to the copper coils. Depending on the voltage thresholds of each coil, whenever the
up button is pressed, the Basys 3 Seven Segment display will not only the direction the metal is being picked up from, but it was also increase the count of
how many metals have been detected from either the left, middle, or right by one. When the center button of the Basys 3 board is pressed, all of the data
on the Seven Segment display is reset.
