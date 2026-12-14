# mandelbrot
Draw the mandelbrot set and enable exploration

History

I first wrote this in 1985 on a TRS-80 in Extended Color Basic.
In 1986 I got a 
In 1987 when I got Turbo C, I wrote this for my Leading Edge Model D
(a 4.77 MHz IBM PC clone).
In Dec 2026, nearly 40 years later, I dusted off the code
and ported it run on Linux using SDL 2.0.

Get the code, go to the directory and type "make".

Type "mandelbrot" to run it.

Type "mandelbrot ?" to get a help screen.

Note: the code is simple single threaded.
The most obvious performance upgrade would be multi-threading.
Every point is computed individually, so it's ideal for that.
If you had N cores, with N threads it would run N times as fast.
