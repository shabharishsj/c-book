# Voice: approved passages

Compare every chapter with this file before the newbie review. Both passages were approved by
the reader on 2026-12-30. Copy the manner, not the words.

## Easy passage (from 01-01, "Where lines end")
> Many people expect three lines. There are two, because `printf` does not start a new line for
> you. It prints exactly what is between the quotes and stops there. The next `printf` carries on
> from the same spot.
>
> So a new line on the screen comes from `\n`, not from a new `printf`. It works in the other
> direction as well. One `printf` can print several lines:

What makes it work:
- The reader predicted first, so the text can start from the likely wrong answer.
- What happened, then why, then the rule. The next example follows at once.
- Short, plain sentences. No praise, no jokes, no "simply".

## Hard passage (from the swap pilot, "Send addresses instead" and "Watch the pointers work")
> The function needs to reach the variables in `main`. What tells you where a variable is? Its
> address. So let `main` pass the addresses, and let `swap` follow them.
>
> [the program and its output]
>
> Three things changed, and they belong together:
>
> 1. **The parameters.** `int *x` says that `x` is a pointer to an `int`. It holds an address.
> 2. **The call.** `swap(&a, &b)` passes the address of `a` and the address of `b`.
> 3. **The body.** `*x` means "the variable that `x` points to". During this call, that is `a`.
>
> [table: each line of code, and what it does in this call]
>
> Check two things as you move through the stages. The value stored in `x` is the address of `a`,
> digit for digit. And the arrows never move: `x` points to `a` from start to finish. What changes
> is the value at the *end* of the arrow.

What makes it work:
- The need comes first, the new syntax second.
- General code is translated into this one call, with real names and values.
- It tells the reader exactly what to look at in a diagram.
- The same idea is seen in several ways: code, table, analogy, memory diagram, step-through.

## Reader's feedback
- Approved the writing of 01-01 and the pilot without changes.
- Likes optional extras such as the XOR swap: keep putting them in [Deeper] and [Expert].
- Really likes true stories, such as the Steam bug that opens 01-03: history and real events, told in
  a few plain sentences, with a clear link to the topic. Have one in every chapter where it fits.
- Dislikes code split over two lines and text that stops short of the code panel. Keep code
  inside sentences short.
- Wants calm, modern pages. Since 2026-12-31 with some colour, for character: a colour for each part and
  for each kind of box, and three themes. Did not like streaks, animations and pop-ups.

- **Clear comes before short** (2026-12-30, after the opening of 10-07). Never compress an explanation.
  Take the extra sentences. This holds above all for stories and for the start of a chapter:
  - Say who does what, and why they wanted it: "the owners typed in", not "a time was entered".
  - One step after the other, in the order in which it happened. No step left for the reader to guess.
  - Show the real numbers, in a small table if two cases are compared.
  - Explain a technical word before the story needs it, or leave it out.
  - Test: could somebody who has read only this passage retell it, with the cause?
  - Before the review, check your own draft for what reviewers found most often: a story without its
    cause; a number that appears from nowhere; "it" or "this" with two possible meanings; code
    that uses something explained only later; an exercise without its exact output.

- **Part 10 is the model for clear explanations** (approved 2026-12-30). When unsure, read one of these:
  - a story with its cause and numbers: 10-07, the opening
  - a story in numbered steps: 10-06, "Contradictions in the library"; 10-08, the router story
  - a hard idea in small steps: 10-06, "A list of strings" (pointer to a pointer)
  - an example with people who want something: 10-05, "When rand is dangerous" (the vouchers)
  - a calculation worked out: 10-05, "Fair ranges"; 10-04, "Why to the even number?"

## Habits to keep
- Speak to "you". Say what to notice after each program.
- Honest about limits: where an analogy breaks down, what a tool cannot tell you, what may
  look different on the reader's computer.
- Mistakes are normal, never embarrassing. Show the real message and how to read it.
- A term is bold once, where it is explained.
