Build the design in design.md. It passed its experiment: experiment-notes.md and the record it names have the numbers.

Follow AGENTS.md. Claim the work in a comment on buster#4961 before the first change, and look at buster#7187: if its step 2 has changed the files
that you need since the experiment, measure the experiment's baseline again on today's main before you build, and stop if the saving is gone.

Work on a branch claude/0c-design-NN, in slices that each keep every object byte for byte the same as main's. After each slice compare
instructions, mispredictions and cycles with the prediction on all eight corpora. Stop and report if two slices in a row miss it by more than half.
Delete what you replace, and push every slice. Merge main when it touches your files, and then compare objects again.

Run wf_gates once at the end and open a pull request that says that the timing comes after the review. Leave the review and the sweep to another
session.

End with: what is done and what is missing, predicted against measured for each slice, and the pull request's link.
