
    
***
At the low level it's easy because you control both halves:

   - Entities: the test makes them by hand, so it can give a bad value, leave out a component or link, or put something exactly on the limit.
   - Systems: zox_run(world, zox_id(some_system)) runs one system right then, so you can check before and after with nothing else interfering.

   You already do this. src/streaming/tst/end.c runs stream_end_system with only 23 of 25 chunks visible and checks that loading does not end. It also gives it a solid chunk with no mesh and checks that it isn't counted. Those are fail inputs, and they cost almost nothing.

   Several tests keep the antithesis inside too. src/dungeons/tst/chunks.c carves a dungeon with one corridor missing and expects the comparison to fail.
***

- notes on test calls, unit tests will need this:

***
I'd split it: a script can check that the reason is there, but whether it's a good one is a judgement call.
   - What the runner can enforce: every test must state the bug it catches, or it doesn't run. For example, a line beside where it's added:
   - zox_tst_set_catches("portal_traverse", "a head swaying as you stop sends you back through")
   - The lint fails if that's missing. Your test UI could show the line next to each test's time, so "28 seconds to catch this" is easy to weigh up.
   - What makes the line honest: it should name something a player or developer would notice going wrong. "Checks portals work" is too vague. "You fall through the floor when you come out" is good.
   - What proves it: put the bug back and see the test fail. Your docs already ask for this (doc/patterns/tests.md, "Prove the check can fail"). I did it for the swaying head test: it failed before the fix and passed after. The commit message could say so.
   - Useful over time is the more nuanced part, so I'd use evidence rather than a rule:
        - Caught a real bug: keep it, and consider making it automatic.
        - Fails at random: fix it or make it manual, because people stop trusting it.
        - Never failed and slow: review it. Don't delete it automatically, since it may guard something rare but serious, like losing saves.
        - Same bug as another test: keep the faster one.
   - That needs a history of failures, which the UI could collect from the results files.
- thoughts on above: i think it doesnt need to catch bugs, but test for regression
    - so showinng what it will catch
    - linting that line, its meta data about the test, but its important it has it
***
    
Notes on binary optimization runs:

What about running the binary once for a module and then just run all tests?
-----

- Yes, for micro tests that makes the most sense. Right now each test gets its own run: --tst <name> is documented as running one test and then exiting, and I saw the portals module's program started that way for portal_views. I couldn't open the runner just now to check for exceptions.

   It fits how things are already built, since each module compiles to its own test program. You'd add something like --tst-all: start once, run every micro test in that module, and print a result for each.

   What you give up is isolation, so it needs a few rules:
   - Crashes: one crash would take the rest of the module's tests down. The runner should note which test it was on, then start again from the next one.
   - Leftovers: each test must delete its entities and put back any globals or settings it changed. The runner could compare the entity count before and after, and fail a test that leaves some behind, which would catch real cleanup bugs too.
   - Order: a test could pass only because another ran before it. Shuffling the order now and then, and printing the seed, would expose that.
   - Errors and timeouts: these need counting per test, not per run.

   I'd keep one run per test for anything that needs a window, a world or special launch settings, and for the manual tests. You'd still be able to run a single micro test by name when you're debugging it.

   Before building it, time one module both ways. If startup is most of the time, as I'd expect for tests that take milliseconds, this could be one of the biggest savings towards your 5 minutes. It can be added from the main conversation, and it belongs in your doc/todo/tests.md list.
