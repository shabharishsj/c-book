# Part 2 wrap-up

At the beginning of this part, your programs could only repeat fixed texts. Now they store values, calculate, compare and print the results in neat columns. In this chapter you put all of that into one useful program, and then you test your memory with questions from both parts.

::: goals
- Plan and write a program with several calculations
- Choose the right type for each value
- Check a program with numbers that you worked out by hand
- Find out which chapters deserve a second look
:::

## What you can do now [Core]

| Can you ... | If not, look here |
|---|---|
| create a variable, change it, and trace its value? | [Variables and int](02-01-variables-and-int.md) |
| find a good name, and write a comment that says why? | [Comments, names and layout](02-02-comments-names-and-layout.md) |
| print a number in a column of 8 places, with 2 digits after the point? | [Printing with printf](02-03-printing-with-printf.md) |
| split 135 minutes into hours and minutes? | [Arithmetic](02-04-arithmetic.md) |
| say why `1 / 2` is 0, and how to get 0.5? | [Numbers with a decimal point](02-05-numbers-with-a-decimal-point.md) |
| turn the character `'7'` into the number 7? | [Characters](02-06-characters.md) |
| explain the difference between `=` and `==`? | [True, false and comparing](02-07-true-false-and-comparing.md) |
| name three cases of undefined behaviour? | [When C makes no promise](02-08-when-c-makes-no-promise.md) |

Which type for which value? Three questions are enough for the types that you know:

```flow alt="Is it a yes or no? Then bool. Is it a single character? Then char. Do you count it? Then int. Do you measure it? Then double."
Yes or no? -yes-> bool
Yes or no? -no-> A single character?
A single character? -yes-> char
A single character? -no-> Do you count it?
Do you count it? -yes-> int
Do you count it? -no-> you measure it: double
```

If you measure something, but only in whole units, such as full minutes or whole centimetres, an `int` is fine as well. Then you can also use `/` and `%` to split it.

## Project: a unit converter [Core]

You will write a program that converts five values into other units. The values are fixed: they stand in variables at the top of the program. (From Part 3 on, the user will be able to type them.)

This is the finished output. Look at the digits after the point: the kilometres have three of them, the miles two, and the inches and the temperatures one. All other numbers are whole numbers:

```
UNIT CONVERTER
--------------------------------------
Height       175 cm = 5 ft 8.9 in
Temperature  21.5 C = 70.7 F
Time         1000 min = 16 h 40 min
Distance     42.195 km = 26.22 miles
Byte         200 = 0xc8
```

### Step 1: understand it

These are the rules:

| Conversion | Rule |
|---|---|
| centimetres to inches | an inch is 2.54 cm |
| inches to feet (ft) and inches (in) | a foot has 12 inches; the feet are a whole number, and the rest is shown in inches |
| Celsius to Fahrenheit | multiply by 9, divide by 5, add 32 |
| minutes to hours and minutes | an hour has 60 minutes |
| kilometres to miles | a mile is 1.609344 km |

Before you write any code, take a calculator and work out all five results by hand. Write down the steps in between as well. For the height, for example, 175 / 2.54 is 68.8976 inches. How many whole feet are in that? What is left?

Then decide on the type of each variable. The height is given as a whole number of centimetres, but what about the inches? And the byte is a whole number from 0 to 255, so an `int` is fine for it.

### Step 2: build it in pieces

1. Create `my-work/02-99/ex1.c` with `#include`, `main` and `return 0;`. Print the title and the line of 38 dashes. Compile it and run it.
2. Declare the variables for the five values, with units in their names, such as `height_cm`.
3. Add *one* conversion, print it, and compare it with your calculator. Begin with the time, because you have done it before.
4. Then do the byte, the temperature and the distance.
5. The height is the hardest. Leave it for the end.

::: tip One line, one format
All lines begin with a name in a field of 13 places, on the left. So all your format strings can begin with `%-13s`.
:::

::: project 1 The converter
Print exactly the output shown above. All results must be calculated from the variables: if you change a value at the top, everything else must follow. To check your program, type
`python3 ../../tools/try.py 02-99 1` in the folder `my-work/02-99`.

::: hint
Which lines need a `double`? Be careful with `9 / 5`.
:::

::: hint
For the height, make three variables: all the inches as a `double`, the feet as an `int`, and the inches that are left as a `double`.
:::

::: hint
`(int)(inches / 12)` cuts off the part after the point and gives the feet. What is left is `all_inches - feet * 12`. (The `%` operator does not work with a `double`.)
:::

::: solution
```c file=ex1.c
#include <stdio.h>

/* Converts five fixed values into other units. */
int main(void)
{
    int height_cm = 175;
    double celsius = 21.5;
    int total_minutes = 1000;
    double distance_km = 42.195;    // a marathon
    int byte = 200;

    double all_inches = height_cm / 2.54;
    int feet = (int)(all_inches / 12);
    double inches = all_inches - feet * 12;

    double fahrenheit = celsius * 9.0 / 5.0 + 32.0;
    double miles = distance_km / 1.609344;

    printf("UNIT CONVERTER\n");
    printf("--------------------------------------\n");
    printf("%-13s%d cm = %d ft %.1f in\n", "Height", height_cm, feet, inches);
    printf("%-13s%.1f C = %.1f F\n", "Temperature", celsius, fahrenheit);
    printf("%-13s%d min = %d h %d min\n", "Time", total_minutes, total_minutes / 60, total_minutes % 60);
    printf("%-13s%.3f km = %.2f miles\n", "Distance", distance_km, miles);
    printf("%-13s%d = 0x%02x\n", "Byte", byte, byte);
    return 0;
}
```

```output for=ex1.c
UNIT CONVERTER
--------------------------------------
Height       175 cm = 5 ft 8.9 in
Temperature  21.5 C = 70.7 F
Time         1000 min = 16 h 40 min
Distance     42.195 km = 26.22 miles
Byte         200 = 0xc8
```
:::
:::

### Step 3: test it

The script checks only one set of values. A good test uses others, for which you know the answer. (Your variables may have other names. When you have finished, put the old values back.)

| Value | Set it to | You should see |
|---|---|---|
| `celsius` | 0, then 100 | 32.0, then 212.0 |
| `celsius` | -40 | -40.0; it is the same in both units |
| `total_minutes` | 59, 60 and 61 | 0 h 59 min, 1 h 0 min, 1 h 1 min |
| `distance_km` | 1.609344 | 1.00 miles (the kilometres are shown as 1.609) |
| `byte` | 255 | 0xff |

Look at the values around 60. Mistakes like to hide at such limits.

### Step 4: make it yours

Copy the file, so that the checked version stays as it is, and add conversions that *you* need: litres to gallons, your currency to another one, the speed of a runner. For each one, find the rule, work out an example by hand, and only then write the code.

::: mental-model Lockers with labels
Each value in your program lies in a [locker with a name](02-01-variables-and-int.md). With units in the names, such as `height_cm` and `inches`, you can see from outside what fits together. `height_cm + inches` looks wrong at once.

**Where this breaks down:** only *you* see the units. For the compiler, all these are just numbers, and it will add centimetres to inches without a word. You know from the story of [the Mars orbiter](01-07-how-to-think-through-a-problem.md) what that can cost.
:::

::: bug-story A plane without fuel
In July 1983, a new Boeing 767 of Air Canada ran out of fuel in the middle of its flight, high above Canada. How can that happen?

1. The instrument that shows the amount of fuel was broken. So before the flight, people measured the fuel in the tanks by hand, in *litres*.
2. But for a flight, you need to know its *weight*. So they multiplied the litres by the weight of one litre.
3. For this weight, they used the number 1.77, as always. One litre of the fuel weighs 1.77 *pounds*. (A pound is a unit of weight, a little less than half a kilogram.) All older planes of the company counted in pounds.
4. But this new plane counted in *kilograms*. So everybody took the result for kilograms. They had fuel added until their calculation gave 22,300, the number of kilograms that the flight needed.

| | What they believed | What was true |
|---|---|---|
| Needed for the flight | 22,300 kilograms | 22,300 kilograms |
| In the tanks | 22,300 kilograms | 22,300 *pounds*, which is about 10,100 kilograms |

So the plane had less than half of the fuel it needed, and both engines stopped. Without engines, the pilots let the heavy plane glide down, and landed it on an old airfield at Gimli. Nobody was seriously hurt.

The calculation itself had no mistake: there really were 22,300 pounds in the tanks. But the result was read with the wrong unit.
:::

## One more repair [Core]

::: exercise 2 The broken weather station
This program should print the five lines below. It has six mistakes from the whole of Part 2. GCC reports only some of them. Save it as `my-work/02-99/ex2.c`, and check it with `python3 ../../tools/try.py 02-99 2`.

```
Station C
average: 18.5
warm: 0
wind: 7 m/s
humidity: 60%
```

"Warm" means at least 20 degrees on average.

```c file=ex2-starter.c starter
#include <stdio.h>

int main(void)
{
    char station = "C";
    int morning = 15;
    int noon = 22;
    int wind;

    double average = (morning + noon) / 2;
    bool warm = average => 20;

    printf("Station %c\n", station);
    printf("average: %.1f\n", average);
    printf("warm: %d\n", warm);
    printf("wind: %d m/s\n", wind);
    wind = 7;
    printf("humidity: %d%\n", 60);
    return 0;
}
```

::: hint
Fix the messages of GCC one at a time. They lead you to five of the mistakes. (The one with the words "makes integer from pointer" is about the quotes in the line that it names.)
:::

::: hint
The last one is in the calculation of the average. What are the types in it?
:::

::: solution
```c file=ex2.c
#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    char station = 'C';
    int morning = 15;
    int noon = 22;
    int wind = 7;

    double average = (morning + noon) / 2.0;
    bool warm = average >= 20;

    printf("Station %c\n", station);
    printf("average: %.1f\n", average);
    printf("warm: %d\n", warm);
    printf("wind: %d m/s\n", wind);
    printf("humidity: %d%%\n", 60);
    return 0;
}
```

```output for=ex2.c
Station C
average: 18.5
warm: 0
wind: 7 m/s
humidity: 60%
```

The six mistakes: double quotes for a character; the missing `stdbool.h`; `=>`; a division of two `int`s; `wind` used before it has a value; and a single `%`.
:::
:::

::: mistake Trusting a result because it looks good
In the weather station, one mistake gives no message at all. The program prints a number, and it looks like a perfectly good temperature. Nothing about it tells you that it is wrong.

**How to avoid it:** work out one result by hand, and choose the numbers with care. The average of 14 and 22 is exactly 18, and with these numbers, the broken program is right by accident. Only with numbers such as 15 and 22, whose average is not a whole number, do you see the mistake.
:::

## Mixed quiz [Core]

These questions come from Parts 1 and 2. Try to answer before you look at the choices.

```quiz
Q: `int a = 9; int b = 2; double q = a / b;` What is `q`?
- [ ] 4.5 :: The type of `q` does not influence the division. Two `int`s are divided.
- [ ] 5.0 :: The division of `int`s does not round.
- [x] 4.0 :: Yes. `9 / 2` is 4, and then the 4 is stored as a `double`.
why: C works out the right side first, on its own. `(double)a / b` would give 4.5.

Q: What does `printf("[%4d]\n", 12);` print?
- [x] `[  12]` :: Yes. Four places, with the number on the right.
- [ ] `[12  ]` :: For that, you need `%-4d`.
- [ ] `[0012]` :: For that, you need `%04d`.
why: Without a flag, a number stands on the right side of its field.

Q: GCC reports an error in line 12, but line 12 is correct. What do you do?
- [x] Look at the lines before it, for a missing `;`, quote or bracket :: Yes. GCC names the place where it noticed the problem.
- [ ] Rewrite line 12 in another way :: The mistake would still be there.
- [ ] Turn off the warnings :: It is an error, and it would not go away.
why: The cause stands at the named place or before it.

Q: `int x = 3; x == 5; printf("%d\n", x);` What is printed?
- [ ] 5 :: `==` does not change anything.
- [ ] 0 :: 0 is the answer to the question, but `x` is still 3.
- [x] 3 :: Yes. The second statement asks a question and ignores the answer.
why: `==` compares, and `=` stores. GCC warns about a `statement with no effect`.

Q: Which number is `0x1f`?
- [ ] 15 :: That is only the `f`.
- [ ] 25 :: `f` is 15, not 9.
- [x] 31 :: Yes. 16 + 15.
why: The left digit is worth 16, and the right one 1.

Q: `char c = 'x'; c++;` What is in `c`?
- [x] `'y'` :: Yes. The letters stand in order.
- [ ] An error :: A `char` holds a number, so you can add 1.
- [ ] `'x1'` :: Adding does not join characters.
why: A character is a number, and the next number is the next letter.

Q: Which of these is undefined behaviour?
- [ ] `int n = 7.9;` :: The part after the point is cut off. That is a clear rule.
- [x] `int n; int m = n + 1;` :: Yes. `n` is read before it has a value.
- [ ] `int n = -7 / 2;` :: The result is -3, by a clear rule.
why: Surprising results can be well defined. Reading a variable without a value is not.

Q: `./convert && echo done` prints the output of `convert`, but not `done`. Why?
- [x] `main` in `convert` returned a number other than 0 :: Yes. `&&` goes on only after success.
- [ ] `echo` is only for numbers :: It prints any arguments.
- [ ] `convert` printed a newline at the end :: The shell does not look at the output.
why: 0 means success. Look at the `return` of the program.

Q: You add 0.1 ten times to a `double` that starts at 0.0. Then `sum == 1.0` gives 0. Why?
- [ ] `==` is not allowed for `double` :: It is allowed, but it asks for equality to the last bit.
- [x] 0.1 cannot be stored exactly, and the small errors add up :: Yes. Never use `==` for calculated `double`s.
- [ ] Because the processor makes mistakes when it is fast :: It works exactly by its rules.
why: Most decimal numbers are stored only approximately.

Q: A box holds 12 bottles. You have 50 bottles. You fill one box after the other. Which expression gives the number of bottles in the last box, which is *not* full?
- [ ] `50 / 12` :: That is the number of full boxes, 4.
- [ ] `12 % 50` :: That asks what is left when 12 is divided by 50: 12.
- [x] `50 % 12` :: Yes. 50 - 48 = 2.
why: `/` says how often it fits, and `%` says what is left.
```

With eight or more right at the first try, you are ready for Part 3. Otherwise, look at the chapters from the table above, and repeat the quiz in a day or two.

## Summary [Core]

::: summary
- Choose the type by its meaning: `int` for counting, `double` for measuring, `char` for characters, `bool` for yes and no.
- Work out an example by hand first, and use numbers that do not come out even.
- Put units into names.
- Build in small pieces, and check each one.

| Task | Tool |
|---|---|
| split into units | `/` and `%` |
| keep the part after the point | at least one `double` in the division |
| round to an `int` | `(int)(x + 0.5)` |
| columns | `%-13s`, `%8.2f` |
| test for undefined behaviour | `-fsanitize=undefined` |
:::

Your programs can calculate, but they still do the same thing every time, from the first line to the last. In Part 3 they learn to *decide* and to *repeat*. That is the moment when programming really begins.
