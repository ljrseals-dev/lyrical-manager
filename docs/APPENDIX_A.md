# Appendix A — Non-lexical whitelist (used in S4)

```
oh, ooh, ohh, ah, ahh, yeah, yea, yeh, la, na, nah, hey, whoa, woah,
mmm, hmm, uh, uh-huh, ay, ayy, eh, eh-eh, da, dum, doo, sha, shh
```

Classification heuristic for ambiguous cases: a token is VOCALIZED if it is on the whitelist **or** (duration > 0.8 s **and** pitch variance > 2 semitones **and** the token has no lexical neighbors within a 1 s window). Otherwise it defaults to AMBIGUOUS, never to SUNG.
