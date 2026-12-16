# mandelbrot
Draw the mandelbrot set and enable exploration

History

I first wrote this in 1985 on a TRS-80 in Extended Color Basic.
In 1987 when I got Turbo C, I wrote this for my Leading Edge Model D
(a 4.77 MHz IBM PC clone).
In Dec 2026, nearly 40 years later, I dusted off the code
and ported it to run on Linux using SDL 2.0.

Get the code, go to the directory and type "make".

Type "mandelbrot" to run it.

Type "mandelbrot ?" to get a help screen.

Note on Threading

The most obvious performance upgrade is multi-threading.
Every point is computed individually, so they can all run simultaneously
and independently, with no coordination.
If you have N cores, with N threads it runs N times as fast.
The default thread count is 12.
The main thread gives each thread 1/12 of the scan lines.
Each thread computes its scan lines and stores the results in a buffer.
The main thread launches the threads, waits for them to complete,
then scans the buffers and draws the screen.

I may be doing something wrong with the SDL graphics...
On two desktops, running different versions of Ubuntu with different graphics cards & drivers,
it runs perfectly under all settings & conditions.
On my laptop, it's buggy with missing scan lines.
I think it's a bug in SDL on my laptop which has Intel HD graphics,
because I added the "nomodeset" kernel parameter and the problem disappeared.
