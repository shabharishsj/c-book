# Git basics

Do you know such a folder?

```
thermostat.c
thermostat-old.c
thermostat-old2.c
thermostat-works.c
thermostat-works-new-display.c
thermostat-final.c
thermostat-final-REALLY.c
```

Which file is the right one? What is the difference between `works` and `final`? Why was the display changed, and when? And if the new display has a mistake: which lines belonged to it?

Copies answer none of these questions. A **version control system** answers all of them. It remembers each state of your files, together with the date, and with a sentence about the reason. You keep *one* `thermostat.c`, and can go back to every earlier state. The system that nearly everybody uses today is **Git**.

It has more than a hundred commands. For your daily work, you need about ten.

::: goals
- Put a project under version control, and save states with a message
- Look at the history, and at the differences between two states
- Take back changes without fear
- Try something out in a branch, and merge it or throw it away
- Say which files belong into Git, and which do not
:::

## The first commit [Core]

On Ubuntu, `sudo apt install git` installs Git. It wants to know once who you are, because your name is written into each saved state:

```console setup="export GIT_CONFIG_GLOBAL=$PWD/git-settings"
$ git config --global user.name "Ada"
$ git config --global user.email "ada@example.org"
$ git config --global init.defaultBranch main
$ git config --global pull.rebase false
```

(Use your own name. The address becomes public if you publish the project one day. Many people use an address for that which they do not use for anything else. `--global` means: for all projects on this computer. The last two lines choose the usual behaviour at two places where Git would otherwise ask later.)

Our project is a small program. Make a new folder `hello` for it, change into it with `cd`, and save this file there. For now, the program can only greet:

```c file=hello.c
#include <stdio.h>

int main(void)
{
    printf("Hello!\n");
    return 0;
}
```

```output for=hello.c
Hello!
```

```console setup="export GIT_CONFIG_GLOBAL=$PWD/../git-settings GIT_AUTHOR_DATE='2027-01-04 09:00 +0000' GIT_COMMITTER_DATE='2027-01-04 09:00 +0000'; git config --global user.name Ada; git config --global user.email ada@example.org; git config --global init.defaultBranch main; mkdir hello; mv hello.c hello; cd hello"
$ git init
Initialized empty Git repository in ~/11-11-git-basics/hello/.git/
$ git status
On branch main

No commits yet

Untracked files:
  (use "git add <file>..." to include in what will be committed)
	hello.c

nothing added to commit but untracked files present (use "git add" to track)
```

- **`git init`** makes a **repository** out of this folder, a place where Git keeps the history. All of it lies in a hidden folder `.git`. You never change anything in there yourself.
- **`git status`** is the most important command of all. It changes nothing. It says where you are, and what you could do next. Type it whenever you are unsure.

At the moment, `hello.c` is *untracked*: Git sees the file, but does not care about it. Now you save the first state. This takes two steps:

```console continue
$ git add hello.c
$ git commit -m "Print a greeting"
[main (root-commit) 13245b8] Print a greeting
 1 file changed, 7 insertions(+)
 create mode 100644 hello.c
$ git log
commit 13245b884de1019e4e90c0dbafcf913b6c5019c8 (HEAD -> main)
Author: Ada <ada@example.org>
Date:   Mon Jan 4 09:00:00 2027 +0000

    Print a greeting
```

- **`git add`** chooses what should be saved.
- **`git commit`** saves it. Such a saved state is called a **commit**. With `-m`, you write the *message*, a short sentence about it.
- **`git log`** shows the history, the newest commit first.

The long number behind `commit` is the **hash** that you know from [the last chapter](11-10-cmake-beyond-your-computer.md). It is calculated from the content, but also from your name, the time and the message. So yours is different from the one in the book. It is the real name of this commit. In commands, the first seven characters are enough. (`HEAD -> main` says where you are. It is explained below.)

In your terminal, `git log` and `git diff` may show their text page by page. You move with the arrow keys, and leave with `q`, as with `man`.

## Three places for a file [Core]

Why two steps? Because there is a place in between. In Git, a change goes through three stations:

```flow alt="The working folder: you edit files. git add puts changes into the staging area. git commit saves the staging area as a new commit in the repository."
Working folder: here, you edit your files -git add-> Staging area: chosen for the next commit -git commit-> Repository: saved, with date and message [good]
```

- The **working folder** is what you see in your editor.
- The **staging area** contains the files as they should be in the next commit.
- The **repository** contains all commits.

::: mental-model Packing a parcel
Things lie about on your table: this is the working folder. You want to send some of them, but not all. So you take a box, and put in what belongs together: `git add`. You can look into the box, take something out again, or add something. Then you close the box, stick a label on it with "winter clothes for Ben", and hand it in: `git commit`. From now on, nobody changes its content any more.

The box in the middle is useful because it lets you *sort*. If you have repaired a mistake and also changed the display, you can make two parcels out of it, with two labels.

**Where this breaks down:** a parcel is gone when you have sent it. In Git, the things also stay on your table. And each commit describes *all* files of the project, also those that you have not changed. So from every commit, Git can bring back the whole project.
:::

Let us change the program. It should also say goodbye:

```console continue
$ sed -i 's/    return 0;/    printf("Bye!\\n");\n    return 0;/' hello.c
$ git status -s
 M hello.c
$ git diff
diff --git a/hello.c b/hello.c
index a9f911c..f848b0c 100644
--- a/hello.c
+++ b/hello.c
@@ -3,5 +3,6 @@
 int main(void)
 {
     printf("Hello!\n");
+    printf("Bye!\n");
     return 0;
 }
```

`git status -s` is the short form, with one line for each file that differs from the last commit. `M` means "modified". Later, you will also see `??` for a file that Git does not know yet, and `A` for one that was newly added. If nothing is printed, nothing has changed. **`git diff`** shows what has changed since the last `add`. You read it like this:

- `---` and `+++` name the old and the new version of the file.
- `@@ -3,5 +3,6 @@` is the place: 5 lines from line 3 in the old file, 6 lines from line 3 in the new one.
- A line with a `-` in front was removed. A line with a `+` was added. All others are only there so that you see where you are.

Make it a habit to look at `git diff` before each `git add`. (After that, it shows nothing more, because the change is already in the staging area. `git diff --staged` shows what is in there.) You will find forgotten `printf` lines, and changes that you did not want at all.

```console continue
$ git add hello.c
$ git commit -q -m "Say goodbye at the end"
$ git log --oneline
9581c7d (HEAD -> main) Say goodbye at the end
13245b8 Print a greeting
```

(`-q` means "quiet". `--oneline` shows one line for each commit.)

::: tip What is a good commit?
**One idea in each commit.** "Repair the overflow in the sum" is one. "Various changes" are five, and nobody will find the right one later.

**A message that begins with a verb** and completes the sentence "If you take this commit, it will ...": *repair the overflow*, *print US gallons*. *What* has changed is visible in the diff. So if there is more to say, write down the *why*. (Use several `-m` for that: each one becomes a paragraph of its own.)

**Often.** Whenever something works, commit it. Then you have a safe place to go back to before the next experiment.
:::

```quiz
Q: You have changed `a.c` and `b.c`. You type `git add a.c` and then `git commit -m "Repair a"`. What is in the commit?
- [ ] Both changes :: `b.c` was not chosen.
- [x] Only the change in `a.c` :: Yes. The change in `b.c` stays in your working folder, for a later commit.
- [ ] Nothing, because `b.c` is missing :: Git does not demand that everything is saved.
why: A commit contains what is in the staging area.
```

## Going back [Core]

This is what all the effort is for. There are three cases, and each one has its command.

**You have changed a file, and want to throw the change away.** `git restore` brings back the file as it was at the last `git add` or commit:

```console continue
$ echo 'this line is nonsense' >> hello.c
$ git status -s
 M hello.c
$ git restore hello.c
$ git status -s
```

The second `git status -s` prints nothing: the file is as before. Be careful: the change is gone for good. It was neither added nor committed, so Git has never seen it, and cannot bring it back.

**You have added something, but do not want it in the next commit.** `git restore --staged hello.c` takes it out of the staging area again. The file itself stays as it is.

**A commit was a mistake.** `git revert` makes a *new* commit, which does the opposite. (`--no-edit` takes a ready-made message. Otherwise, Git would open an editor for it.)

```console continue
$ git revert --no-edit HEAD
[main c5e269e] Revert "Say goodbye at the end"
 Date: Mon Jan 4 09:00:00 2027 +0000
 1 file changed, 1 deletion(-)
$ git log --oneline
c5e269e (HEAD -> main) Revert "Say goodbye at the end"
9581c7d Say goodbye at the end
13245b8 Print a greeting
$ grep -c Bye hello.c
0
```

`HEAD` is the name for the commit on which you are standing, here the last one. The line with `Bye!` is gone. But the history is still complete: first, it was added, and then it was taken back. Nothing was deleted.

You can also only *look* at an old state, without changing anything. `git show 9581c7d` shows one commit with its changes. (Take a hash from your own `git log`.) And `git show 9581c7d:hello.c` prints the whole file, as it was then:

```console continue
$ git show HEAD~1:hello.c | grep Bye
    printf("Bye!\n");
```

`HEAD~1` means "one commit before `HEAD`", and `HEAD~2` two before.

::: fun-fact Ten days in April
Thousands of people work on Linux. Until 2002, they sent their changes by e-mail, as patches (texts like the output of `git diff`). Then the project began to use BitKeeper, a commercial version control system. Its company let the Linux developers use it for free.

In 2005, there was a quarrel. A programmer wanted to get at the history of Linux without BitKeeper, and had found out how one could talk to its server with a program of their own. For the company, this was against the rules of the free use. Linus Torvalds, the founder of Linux, tried to make peace between the two, and failed. So the developers could no longer use BitKeeper for free. Suddenly, one of the largest projects in the world had no tool.

Torvalds decided to write his own. After about one day, it could already store its own source text. After about ten days, the first changes to Linux were saved with it. This was the beginning of Git.

It explains a lot about Git. It was made for a project with thousands of people, in which everybody has the complete history on their own computer, and in which one merges all the time.
:::

## Branches: try something out [Core]

You want to change a lot, and do not know whether it will work. Meanwhile, the good version should stay as it is. For this, there are **branches**.

A branch is a line of commits with a name. Until now, you have worked on the branch `main`. With `git switch -c NAME`, you make a new one ("c" for *create*), and change to it:

```console continue
$ git switch -c weather
Switched to a new branch 'weather'
$ sed -i 's/Hello!/Hello! It is sunny today./' hello.c
$ git commit -q -a -m "Talk about the weather"
$ git log --oneline -n 2
9f8a340 (HEAD -> weather) Talk about the weather
c5e269e (main) Revert "Say goodbye at the end"
```

(`-a` adds all changes in files that Git already knows. It saves you the `git add`, but not the look at `git diff`.)

Now change back to `main`, and look into the file:

```console continue
$ git switch main
Switched to branch 'main'
$ grep Hello hello.c
    printf("Hello!\n");
```

The sun has disappeared! Git has exchanged the files in your folder. In `main`, there never was any weather. Both states exist at the same time, and you walk back and forth between them.

Is the experiment good? Then you bring it into `main`, with **`git merge`**:

```console continue
$ git merge weather
Updating c5e269e..9f8a340
Fast-forward
 hello.c | 2 +-
 1 file changed, 1 insertion(+), 1 deletion(-)
$ grep Hello hello.c
    printf("Hello! It is sunny today.\n");
$ git branch -d weather
Deleted branch weather (was 9f8a340).
```

*Fast-forward* means: nothing had happened in `main` in the meantime. So Git only had to move the name `main` forward to the newest commit. The branch is no longer needed, and `git branch -d` deletes its name. The commits stay.

And if the experiment is a failure? Then `git switch main`, and `git branch -D weather`, with a capital D: "delete it, although it was not merged." Your `main` has never noticed anything.

### When both sides have changed

Usually, something happens in both branches. If different places are concerned, Git joins them by itself. But if the *same* lines were changed in both, it cannot know which version is right. This is called a **conflict**:

```console continue setup="git config --global core.pager cat"
$ git switch -q -c spanish
$ sed -i 's/Hello!/Hola!/' hello.c && git commit -q -a -m "Greet in Spanish"
$ git switch -q main
$ sed -i 's/Hello!/Good morning!/' hello.c && git commit -q -a -m "Greet more politely"
$ git merge spanish
Auto-merging hello.c
CONFLICT (content): Merge conflict in hello.c
Automatic merge failed; fix conflicts and then commit the result.
$ sed -n '5,9p' hello.c
<<<<<<< HEAD
    printf("Good morning! It is sunny today.\n");
=======
    printf("Hola! It is sunny today.\n");
>>>>>>> spanish
```

This looks alarming at first, but nothing is broken. Git has written *both* versions into the file, and marked them:

- Between `<<<<<<< HEAD` and `=======` stands the version of the branch on which you are, `main`.
- Between `=======` and `>>>>>>> spanish` stands that of the other branch.

Now you decide. Open the file in the editor, and turn these five lines into what you want. That can be one of the two versions, or a mixture of both. The three marker lines must go. Then you tell Git that it is done:

```console continue
$ sed -i '/^<<<<<<<\|^=======\|^>>>>>>>/d; /Good morning/d' hello.c
$ sed -n '5,7p' hello.c
    printf("Hola! It is sunny today.\n");
    return 0;
}
$ git add hello.c
$ git commit -q -m "Merge the Spanish greeting"
$ git log --oneline --graph -n 4
*   28b17bb (HEAD -> main) Merge the Spanish greeting
|\  
| * 6e9b527 (spanish) Greet in Spanish
* | 5c14eb7 Greet more politely
|/  
* 9f8a340 Talk about the weather
```

(The first command is only for this book. It does what you would do in the editor: it deletes the three markers and the line that we do not want.) `--graph` draws the branches with lines, the newest commit at the top. Each `*` is a commit. Read it from below: after the weather, the way divides into two, with one commit on each side, and at the top, both come together again. After a merge, always build and test. That there was no conflict only means that different *lines* were changed. Whether the result makes sense, Git does not know.

If you do not want to go on in the middle of a conflict: `git merge --abort` brings back the state from before the `git merge`.

```quiz
Q: In `main`, somebody renames the function `level` to `level_percent`, everywhere. In another branch, a new file is written that calls `level`. What happens when merging?
- [ ] Git reports a conflict :: No line was changed on both sides.
- [ ] Git renames the function in the new file as well :: Git compares lines. It does not know C.
- [x] Git merges without a word, and the program does not build :: Yes. That is why you build and test after each merge.
why: A merge without conflicts is not a merge without mistakes.
```

## What belongs into Git? [Core]

A simple rule: **everything that a human has written, and nothing that can be made from it again.**

| Into Git | Not into Git |
|---|---|
| `.c` and `.h` files | object files, libraries, programs |
| `Makefile`, `CMakeLists.txt`, `CMakePresets.json` | the folder `build` |
| tests, and the data for them | reports of the tests |
| a `README` that says how to build the project | settings of your own editor, `CMakeUserPresets.json` |
| | passwords and keys, *never* |

For the right column, you write a file with the name `.gitignore` into the main folder of the project. Each line contains a pattern. What fits is ignored. (In the folder `code/` of this book, the file is called `gitignore-example`, so that it does not have an effect there. In the commands below, it is copied to its right name.)

```text file=gitignore-example
# made by the build
build/
*.o
*.a

# only for my computer
CMakeUserPresets.json
.vscode/
```

```console continue
$ mkdir build && touch build/hello build/hello.o
$ git status -s
?? build/
$ cp ../gitignore-example .gitignore
$ git status -s
?? .gitignore
$ git add .gitignore && git commit -q -m "Ignore the results of the build"
```

- `build/` with a slash at the end: a folder with this name, and everything in it.
- `*.o`: all files with this ending, in every folder.
- Lines with `#` are comments.

`.gitignore` itself belongs into Git, so that it holds for everybody.

One thing is often misunderstood: `.gitignore` has an effect only on files that Git does *not know yet*. If you have already committed `hello.o`, it stays under control. `git rm --cached hello.o` removes it from Git, and leaves it in your folder.

::: bug-story A key in the history
A commit is hard to get rid of, and this is usually an advantage. With passwords, it is a trap. You write a password into the program, "only for testing", and commit it. The next day, you notice it, delete the line, and commit again. Now it is gone.

It is not. It is still in the first commit, and everybody who has the repository can read it there, with a single `git show`. If the project is public, criminals find it. They let programs search all new commits on public websites, day and night, and use the keys, for example to rent computers at your expense. In 2019, scientists of North Carolina State University published a study about this. They found more than 100,000 public projects on GitHub that contained secret keys, and each day, thousands of new ones were added.

So if it has happened: *change the password*, at once. That is the only repair that really helps. To delete it from the history as well is possible, but by then, somebody may have read it.

It is better that it never gets in. A secret belongs in a file that is in `.gitignore`, or in an environment variable, as in [Arguments and environment](09-20-arguments-and-environment.md).
:::

## Working with others [Core]

Up to now, everything was on your own computer, and Git works completely without the internet. To share a project, one makes a second copy of the repository in a place that everybody can reach. This copy is called a **remote**. Mostly, it lies on a website such as GitHub, GitLab or Codeberg.

Three commands connect both:

- **`git clone ADDRESS`** fetches a whole repository with its complete history. You do this once.
- **`git push`** sends your new commits to the remote.
- **`git pull`** fetches the new commits of the others, and merges them into your branch.

You can try this out without any website. A remote may also be a folder. Two people are playing here: you in the folder `hello`, and Ben in the folder `ben`. Between them lies `shared.git`, where neither of them works. (`--bare` means: only the history, without files to edit.)

```console continue
$ git init -q --bare ../shared.git
$ git remote add origin ../shared.git
$ git push -q -u origin main
$ git clone -q ../shared.git ../ben
$ cd ../ben
$ echo 'How to build: gcc hello.c -o hello' > README
$ git add README && git commit -q -m "Explain how to build"
$ git push -q
$ cd ../hello
$ git pull -q
$ ls
README	build  hello.c
```

- `git remote add origin ADDRESS` tells your repository where the shared one is. `origin` is the usual name for it.
- `git push -u origin main` sends your branch `main` there for the first time. The `-u` remembers the connection. From then on, `git push` and `git pull` are enough.
- Ben has cloned it, written a `README`, and pushed it. You have pulled it, and now you have the file as well.

With a website, it works in the same way. You create an empty repository there, and it shows you the address for `git remote add`.

What if both of you have changed something? Then your `push` is refused, with the word `rejected`. This is not a mistake. Git only says: "There is something new that you do not have yet." So first `git pull`, resolve any conflicts, build, test, and then `git push`.

::: in-firmware Which program is on the device?
A device comes back from a customer, with a fault. Which version of the program is on it? If you can read the hash of the commit from the device, you can fetch exactly this state, and look for the mistake in the right source text.

So many projects let the build put it in. `git describe --always --dirty` prints the hash or the last tag, and adds `-dirty` if there were changes that nobody had committed. CMake can call this command (with `execute_process`), and hand the text on with `target_compile_definitions`. A firmware with `-dirty` in its version should never leave the house: nobody can say later what was in it.
:::

## Mistakes everyone makes [Core]

::: mistake Too many files in the first commit
Somebody has built the project first, and then types `git add .`, which means "everything in this folder":

```console setup="export GIT_CONFIG_GLOBAL=$PWD/../git-settings; git config --global user.name Ada; git config --global user.email ada@example.org; git config --global init.defaultBranch main; mkdir p; mv hello.c p; cd p"
$ git init -q
$ mkdir build && gcc -std=c17 hello.c -o build/hello
$ git add .
$ git status -s
A  build/hello
A  hello.c
```

**What you see:** the finished program would be saved as well. From now on, each build changes it, and each commit contains a new copy. The repository becomes large, and every merge leads to conflicts in files that nobody has written.

**Why:** there is no `.gitignore` yet.

**Fixed:** `git rm -r --cached build`, then write a `.gitignore`.

**How to avoid it:** `.gitignore` belongs into the *first* commit. And always look at `git status` before you commit.
:::

::: mistake Lost in an old state
You want to look at the first version, and type `git switch --detach HASH`, or in older guides `git checkout HASH`.

**What you see:** Git speaks of a "detached HEAD". All files look as they did then. If you make a commit now, and later change back to `main`, it seems to have disappeared.

**Why:** you are standing on a commit, and not on a branch. New commits then belong to no name.

**Fixed:** to go back: `git switch main`. If you have already made commits here that you want to keep: `git switch -c rescue` gives them a name.

**How to avoid it:** for looking only, `git show HASH:file` is enough.
:::

Some shorter ones:

- **Committing only once a week.** Then a commit contains twenty ideas, and `git revert` takes back all of them.
- **Messages such as "fix" and "update".** In three months, they do not tell even yourself anything.
- **`git commit` without `git add`.** Git says `no changes added to commit`, and saves nothing.
- **Relying on `git commit -a` for new files.** It takes only files that Git already knows. A new file needs `git add`.
- **`git push --force`.** It overwrites the history of the others. Leave it alone if you are not working by yourself.
- **Copying the folder, "to be on the safe side".** Then you have two repositories, and the old problem.

::: wondering
**Can I break something for ever?** Hardly, if it was committed. Even if a commit seems to have disappeared, Git keeps it for some weeks. `git reflog` lists all commits on which you have been, with their hashes, and `git switch -c rescue HASH` makes a branch at this place. What is really lost are changes that were *never* committed. That is one more reason to commit often.

**Is Git the same as GitHub?** No. Git is the program on your computer. GitHub is a website on which one can store repositories, and it offers more: lists of errors, discussions, automatic builds.

**Do I need this if I work alone?** Yes. You are not alone. You work together with the person that you were half a year ago, and that person does not answer any e-mails.
:::

## More useful commands [Deeper]

**`git blame file`** shows for each line in which commit it was last changed, and by whom. The name sounds unfriendly. Usually, one wants to know the *reason*, and finds it in the message of that commit.

**`git bisect`** looks for the commit with which a mistake came in. You name a good and a bad state. Git then takes you to the middle, and you say: good or bad. With 1000 commits, it takes about 10 steps. This is the binary search from [Loops you can trust](03-08-loops-you-can-trust.md), over time. If a command can decide by its exit status, `git bisect run ./test` does it all by itself.

**`git stash`** puts your unfinished changes aside, and gives you a clean folder. `git stash pop` brings them back. This is for the call "can you quickly look at something else?".

**`git add -p`** goes through your changes piece by piece, and asks for each one whether it should be in the commit. So one makes two clean commits out of one mixed-up afternoon.

**`git commit --amend`** replaces the last commit, for example because of a spelling mistake in the message. Do this only as long as you have not pushed it.

**`git tag v1.0`** gives a commit a name that stays. `git push origin v1.0` sends it to the remote.

## The exact rules [Expert]

- A commit contains the hash of a complete state of all files (a *tree*), the hash of its parent commits, name, date and message. Its own hash is calculated from all of this. So nobody can change an old commit without giving new hashes to all later ones.
- Git stores each file by its content (a *blob*). Two equal files take up room only once. Similar versions are later packed together, so that only the differences need room.
- A branch is only a small file with a hash in it. That is why branches cost nothing.
- The hash has been SHA-1 with 160 bits from the beginning. Since attacks on SHA-1 have become possible, there are also repositories with SHA-256 (`git init --object-format=sha256`).
- When merging, Git compares three states: both branches, and their last common ancestor. If only one side has changed a place, that side wins. This is called a *three-way merge*. (See exercise 5.)
- Files with Windows line endings (`\r\n`) can make every line look changed. A file `.gitattributes` with the line `* text=auto` makes sure that `\n` is stored in the repository.

## Exercises [Core]

Save your answers in `my-work/11-11/`, and check them from there with
`python3 ../../tools/try.py 11-11 1`. They are C programs again, and each one shows a piece of what happens inside Git. But the best exercise for this chapter is another one: go into your folder `my-work`, type `git init`, and commit your `.c` and `.h` files with `git add '*.c' '*.h'`. (Your finished programs have no ending, so no simple pattern fits them. That is why you choose here what you want, and leave the rest alone.) From now on, save every exercise that you have solved.

::: exercise 1 Predict, then change
This program compares three versions of a line: the one in the last commit, the one in the staging area, and the one in the working folder. It then prints what `git status -s` prints. The first character stands for the staging area, and the second for the working folder. What is printed?

```c file=ex1-start.c
#include <stdio.h>
#include <string.h>

static void status(const char *commit, const char *staged, const char *working)
{
    char first = strcmp(commit, staged) == 0 ? ' ' : 'M';
    char second = strcmp(staged, working) == 0 ? ' ' : 'M';

    printf("[%c%c]\n", first, second);
}

int main(void)
{
    status("int x;", "int x;", "int y;");
    status("int x;", "int y;", "int y;");
    status("int x;", "int y;", "int z;");
    return 0;
}
```

```output for=ex1-start.c predict
[ M]
[M ]
[MM]
```

Save it as `ex1.c`. Add three cases, in which a version is `NULL`, because the file does not exist there:

- If it exists only in the working folder, print `[??]`.
- If it exists in the staging area, but not in the commit, the first character is `A` ("added").
- If it exists in the staging area, but not in the working folder, the second character is `D` ("deleted").

At the end of `main`, add these calls:

```c
    status(NULL, NULL, "int a;");
    status(NULL, "int a;", "int a;");
    status("int x;", "int x;", NULL);
```

They should print `[??]`, `[A ]` and `[ D]`. You may assume that no other combinations occur.

::: hint
`strcmp` must never be called with `NULL`. So ask for `NULL` first.
:::

::: hint
Begin with the case in which `staged` is `NULL`. After that, `staged` is always a text.
:::

::: solution
```c file=ex1.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

static void status(const char *commit, const char *staged, const char *working)
{
    if (staged == NULL) {
        printf("[??]\n");
        return;
    }

    char first = ' ';
    char second = ' ';

    if (commit == NULL) {
        first = 'A';
    } else if (strcmp(commit, staged) != 0) {
        first = 'M';
    }
    if (working == NULL) {
        second = 'D';
    } else if (strcmp(staged, working) != 0) {
        second = 'M';
    }
    printf("[%c%c]\n", first, second);
}

int main(void)
{
    status("int x;", "int x;", "int y;");
    status("int x;", "int y;", "int y;");
    status("int x;", "int y;", "int z;");
    status(NULL, NULL, "int a;");
    status(NULL, "int a;", "int a;");
    status("int x;", "int x;", NULL);
    return 0;
}
```

```output for=ex1.c
[ M]
[M ]
[MM]
[??]
[A ]
[ D]
```

`[MM]` often surprises people: you have added a change, and then have gone on editing. The commit would contain only the first part.
:::
:::

::: exercise 2 Complete the short diff
This program compares two versions of a file. It leaves out the equal lines at the beginning and at the end. What is left in the middle is the change. Complete `show_change`. It prints the lines that are only in the old version with `-`, and then those that are only in the new one with `+`. Save it as `ex2.c`.

```c file=ex2-starter.c starter
#include <stdio.h>
#include <string.h>

struct version {
    const char *lines[10];
    int count;
};

static void show_change(const struct version *old, const struct version *new_one)
{
    /* your code here */
}

int main(void)
{
    const struct version a = {{"int main(void)", "{", "puts(\"Hi\");", "}"}, 4};
    const struct version b = {
        {"int main(void)", "{", "puts(\"Hello\");", "puts(\"Bye\");", "}"}, 5};
    const struct version c = {{"x", "x"}, 2};
    const struct version d = {{"x", "x", "x"}, 3};

    show_change(&a, &b);
    printf("==\n");
    show_change(&a, &a);
    printf("==\n");
    show_change(&c, &d);
    return 0;
}
```

It should print:

```
-puts("Hi");
+puts("Hello");
+puts("Bye");
==
==
+x
```

::: hint
Count first how many lines are equal from the front, and then how many from the back.
:::

::: hint
The last example is the trap: the two counts together must not be larger than the shorter version. So a line that already belongs to the beginning must not count for the end as well.
:::

::: solution
```c file=ex2.c flags="-Wshadow -Wconversion"
#include <stdio.h>
#include <string.h>

struct version {
    const char *lines[10];
    int count;
};

static void show_change(const struct version *old, const struct version *new_one)
{
    int shorter = old->count < new_one->count ? old->count : new_one->count;
    int front = 0;
    int back = 0;

    while (front < shorter
           && strcmp(old->lines[front], new_one->lines[front]) == 0) {
        front++;
    }
    while (back < shorter - front
           && strcmp(old->lines[old->count - 1 - back],
                     new_one->lines[new_one->count - 1 - back]) == 0) {
        back++;
    }
    for (int i = front; i < old->count - back; i++) {
        printf("-%s\n", old->lines[i]);
    }
    for (int i = front; i < new_one->count - back; i++) {
        printf("+%s\n", new_one->lines[i]);
    }
}

int main(void)
{
    const struct version a = {{"int main(void)", "{", "puts(\"Hi\");", "}"}, 4};
    const struct version b = {
        {"int main(void)", "{", "puts(\"Hello\");", "puts(\"Bye\");", "}"}, 5};
    const struct version c = {{"x", "x"}, 2};
    const struct version d = {{"x", "x", "x"}, 3};

    show_change(&a, &b);
    printf("==\n");
    show_change(&a, &a);
    printf("==\n");
    show_change(&c, &d);
    return 0;
}
```

```output for=ex2.c
-puts("Hi");
+puts("Hello");
+puts("Bye");
==
==
+x
```

The real `git diff` also finds several changes in one file. For that, it looks for the longest sequence of lines that both versions have in common.
:::
:::

::: exercise 3 Repair the ignore list
This program decides which files Git ignores. There are three kinds of patterns: `name/` for a folder at the beginning of the path, `*.end` for an ending, and otherwise an exact name of a file, in whatever folder. It should print:

```
build/hello.o: ignored
src/list.o: ignored
src/list.c: kept
builder.c: kept
sub/notes.txt: ignored
mynotes.txt: kept
```

There are three mistakes. Save it as `ex3.c`.

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool matches(const char *pattern, const char *path)
{
    size_t length = strlen(pattern);
    size_t path_length = strlen(path);

    if (pattern[length - 1] == '/') {
        return strncmp(path, pattern, length - 1) == 0;
    }
    if (pattern[0] == '*') {
        return strstr(path, pattern) != NULL;
    }
    return path_length >= length
        && strcmp(path + path_length - length, pattern) == 0;
}

static bool is_ignored(const char *path)
{
    static const char *const patterns[] = {"build/", "*.o", "notes.txt"};

    for (int i = 0; i < 3; i++) {
        if (matches(patterns[i], path)) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    const char *paths[] = {"build/hello.o", "src/list.o", "src/list.c",
                           "builder.c", "sub/notes.txt", "mynotes.txt"};

    for (int i = 0; i < 6; i++) {
        printf("%s: %s\n", paths[i], is_ignored(paths[i]) ? "ignored" : "kept");
    }
    return 0;
}
```

::: hint
`builder.c` also begins with `build`. Which character makes the difference?
:::

::: hint
The `*` itself does not appear in the path. Only what stands behind it must be at the *end* of the path.
:::

::: hint
For an exact name: what must stand in front of it, if anything stands there at all?
:::

::: solution
```c file=ex3.c flags="-Wshadow -Wconversion"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool ends_with(const char *text, const char *end)
{
    size_t length = strlen(text);
    size_t end_length = strlen(end);

    return length >= end_length
        && strcmp(text + length - end_length, end) == 0;
}

static bool matches(const char *pattern, const char *path)
{
    size_t length = strlen(pattern);

    if (length > 0 && pattern[length - 1] == '/') {
        return strncmp(path, pattern, length) == 0;
    }
    if (pattern[0] == '*') {
        return ends_with(path, pattern + 1);
    }

    const char *slash = strrchr(path, '/');
    const char *name = slash == NULL ? path : slash + 1;

    return strcmp(name, pattern) == 0;
}

static bool is_ignored(const char *path)
{
    static const char *const patterns[] = {"build/", "*.o", "notes.txt"};

    for (int i = 0; i < 3; i++) {
        if (matches(patterns[i], path)) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    const char *paths[] = {"build/hello.o", "src/list.o", "src/list.c",
                           "builder.c", "sub/notes.txt", "mynotes.txt"};

    for (int i = 0; i < 6; i++) {
        printf("%s: %s\n", paths[i], is_ignored(paths[i]) ? "ignored" : "kept");
    }
    return 0;
}
```

```output for=ex3.c
build/hello.o: ignored
src/list.o: ignored
src/list.c: kept
builder.c: kept
sub/notes.txt: ignored
mynotes.txt: kept
```

The real rules are a little richer. A folder pattern without another slash fits at any depth, for example. `git check-ignore -v PATH` tells you which line of `.gitignore` is responsible for a file.
:::
:::

::: exercise 4 From an empty file
How many lines has each commit added and removed? Write `ex4.c`. It reads the output of `git diff` from the standard input, and prints a line for each file, and then the total. For

```
diff --git a/hello.c b/hello.c
--- a/hello.c
+++ b/hello.c
@@ -3,4 +3,5 @@
 {
-    puts("Hi");
+    puts("Hello");
+    puts("Bye");
 }
diff --git a/README b/README
--- a/README
+++ b/README
@@ -1 +1 @@
-old
+new
```

it prints

```
hello.c +2 -1
README +1 -1
total +3 -2
```

- The part for the next file begins with a line that begins with `+++ b/`. The rest of this line is the name of the file.
- Lines that begin with `--- ` and `+++ ` do not count as changes. (You may assume that no changed line looks like that.)
- If there is no file at all, print only `total +0 -0`.

Try it on your own project: `git diff HEAD~1 | ./ex4`.

::: hint
When can you print the line for a file? Only when the next one begins, or at the end of the input.
:::

::: hint
Test for the longer beginnings first, `+++ ` and `--- `, and only then for `+` and `-`.
:::

::: solution
```c file=ex4.c flags="-Wshadow -Wconversion" input="diff --git a/hello.c b/hello.c\n--- a/hello.c\n+++ b/hello.c\n@@ -3,4 +3,5 @@\n {\n-    puts(\"Hi\");\n+    puts(\"Hello\");\n+    puts(\"Bye\");\n }\ndiff --git a/README b/README\n--- a/README\n+++ b/README\n@@ -1 +1 @@\n-old\n+new\n"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct changes {
    char name[200];
    int added;
    int removed;
};

static bool starts_with(const char *text, const char *start)
{
    return strncmp(text, start, strlen(start)) == 0;
}

static void print_changes(const struct changes *c)
{
    if (c->name[0] != '\0') {
        printf("%s +%d -%d\n", c->name, c->added, c->removed);
    }
}

int main(void)
{
    char line[1000] = "";
    struct changes file = {"", 0, 0};
    struct changes total = {"total", 0, 0};

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (starts_with(line, "+++ b/")) {
            print_changes(&file);
            file = (struct changes){"", 0, 0};
            line[strcspn(line, "\n")] = '\0';
            snprintf(file.name, sizeof file.name, "%.199s", line + 6);
        } else if (starts_with(line, "+++ ") || starts_with(line, "--- ")) {
            continue;
        } else if (line[0] == '+') {
            file.added++;
            total.added++;
        } else if (line[0] == '-') {
            file.removed++;
            total.removed++;
        }
    }
    print_changes(&file);
    print_changes(&total);
    return 0;
}
```

```output for=ex4.c
diff --git a/hello.c b/hello.c
--- a/hello.c
+++ b/hello.c
@@ -3,4 +3,5 @@
 {
-    puts("Hi");
+    puts("Hello");
+    puts("Bye");
 }
diff --git a/README b/README
--- a/README
+++ b/README
hello.c +2 -1
@@ -1 +1 @@
-old
+new
README +1 -1
total +3 -2
```

```output for=ex4.c input=""
total +0 -0
```

Git can do this by itself: `git diff --stat`, or `git diff --numstat` for other programs.
:::
:::

::: challenge 5 Merge three versions
Git merges by comparing both branches with their last common ancestor. Write `ex5.c`, which does this line by line. The input consists of three versions, one after the other, separated by lines with `---`: first the common ancestor (the state before the branches separated), then ours (the branch on which we are), then theirs (the branch that is merged). All three have the same number of lines, at most 50:

```
red
green
blue
---
red
lime
blue
---
dark red
green
navy
```

For each line, these rules hold:

- Both sides are equal: take it.
- Only one side has changed the line: take the changed one.
- Both have changed it, and differently: a conflict. Print five lines: `<<<<<<< ours`, our line, `=======`, their line, and `>>>>>>> theirs`.

```
dark red
lime
navy
```

At the end, the program hands back the number of conflicts, but at most 100. If the three versions do not have the same number of lines, print `different lengths` on `stderr`, and hand back 101.

::: hint
Compare "ours" with "theirs" first, then "base" with each of the two.
:::

::: hint
If `base` equals `ours`, then only *they* have changed something. So take theirs.
:::

::: solution
```c file=ex5.c flags="-Wshadow -Wconversion" input="red\ngreen\nblue\n---\nred\nlime\nblue\n---\ndark red\ngreen\nnavy\n"
#include <stdio.h>
#include <string.h>

#define MAX_LINES 50
#define MAX_LENGTH 200

struct version {
    char lines[MAX_LINES][MAX_LENGTH];
    int count;
};

/* Reads up to a line with ---, or to the end. */
static void read_version(struct version *v)
{
    char line[MAX_LENGTH] = "";

    v->count = 0;
    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strcmp(line, "---") == 0) {
            return;
        }
        if (v->count < MAX_LINES) {
            strcpy(v->lines[v->count], line);
            v->count++;
        }
    }
}

/* Prints the merged line. Hands back 1 for a conflict, and otherwise 0. */
static int merge_line(const char *base, const char *ours, const char *theirs)
{
    if (strcmp(ours, theirs) == 0 || strcmp(base, theirs) == 0) {
        printf("%s\n", ours);
        return 0;
    }
    if (strcmp(base, ours) == 0) {
        printf("%s\n", theirs);
        return 0;
    }
    printf("<<<<<<< ours\n%s\n=======\n%s\n>>>>>>> theirs\n", ours, theirs);
    return 1;
}

int main(void)
{
    static struct version base;
    static struct version ours;
    static struct version theirs;
    int conflicts = 0;

    read_version(&base);
    read_version(&ours);
    read_version(&theirs);
    if (base.count != ours.count || base.count != theirs.count) {
        fprintf(stderr, "different lengths\n");
        return 101;
    }
    for (int i = 0; i < base.count; i++) {
        conflicts += merge_line(base.lines[i], ours.lines[i], theirs.lines[i]);
    }
    return conflicts;
}
```

```output for=ex5.c
red
green
blue
---
red
lime
blue
---
dark red
green
navy
dark red
lime
navy
```

```output for=ex5.c input="a\nb\n---\nx\nc\n---\ny\nc\n" exit=1
a
b
---
x
c
---
y
c
<<<<<<< ours
x
=======
y
>>>>>>> theirs
c
```

```output for=ex5.c input="a\n---\na\nb\n---\na\n" exit=101
a
---
a
b
---
a
different lengths
```

With at most 50 lines, there can be no more than 50 conflicts, so the exit status always fits. Without the common ancestor, this would not be possible: from `lime` and `green` alone, nobody can tell which one is the *new* version. That is why Git needs the history for merging.
:::
:::

## Quiz [Core]

```quiz
Q: What does `git add` do?
- [ ] It saves the change in the history :: Only `git commit` does this.
- [x] It chooses changes for the next commit :: Yes. They go into the staging area.
- [ ] It sends the file to a server :: This would be `git push`.
why: Working folder, staging area, repository: three places.

Q: A commit from last week was a mistake. The project is shared with others. How do you take it back?
- [x] `git revert HASH` :: Yes. A new commit does the opposite, and the history stays as it is for everybody.
- [ ] Copy the old file from a backup folder :: This works, but then why have Git?
- [ ] Delete the folder `.git` :: Then the whole history is gone.
why: Never change a history that others already have. Add something to it.

Q: Which of these files does *not* belong into Git?
- [ ] `CMakeLists.txt` :: A human has written it, and it is needed for building.
- [ ] `test_level.c` :: Tests belong to the source text.
- [x] `level.o` :: Yes. It can be made again at any time.
why: Everything that is made by a build goes into `.gitignore`.

Q: When merging, Git writes `<<<<<<< HEAD` into your file. What do you do?
- [ ] Clone the repository again :: Then you have the same conflict at the next merge.
- [ ] Commit the file as it is :: Then the markers are in your C code, and it no longer builds.
- [x] Edit the marked place so that it is right, remove the markers, then `git add` and `git commit` :: Yes. Only you know which version is meant.
why: A conflict is a question to you, and not a mistake.

Q: You find your password in an old commit of a public project. What do you do first?
- [ ] Remove the line, and commit again :: It is still in the history.
- [x] Change the password :: Yes. Everything else comes after that.
- [ ] Add the file to `.gitignore` :: This is useful for the future, but does not help now.
why: What was public once must be regarded as known.
```

## Summary [Core]

::: summary
- A commit is a saved state of the project, with a message. Small commits, with one idea each.
- Working folder → `git add` → staging area → `git commit` → repository.
- `git status` and `git diff` before each commit.
- `git restore` throws away what was not committed. `git revert` takes back a commit.
- A branch is for experiments. After each merge, build and test.
- Into Git belongs what humans have written. The rest goes into `.gitignore`. Secrets never.

| To do this | Write this |
|---|---|
| begin | `git init` |
| where am I? | `git status` |
| what have I changed? | `git diff` |
| save | `git add file`, then `git commit -m "Repair ..."` |
| history | `git log --oneline --graph` |
| throw away my changes in a file | `git restore file` |
| take back a commit | `git revert HASH` |
| new branch | `git switch -c name` |
| back, and merge | `git switch main`, then `git merge name` |
| fetch and send | `git pull`, `git push` |
| see an old version | `git show HASH:file` |
:::

With this, you have all the tools that a C project needs: a compiler that you can ask questions, a build that runs by itself, tests, and a memory. In the wrap-up of this part, you will use them all at once. The thermostat gets a real build.
