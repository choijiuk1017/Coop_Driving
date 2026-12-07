# Player walking and sprinting

- Hold Left Shift or Right Shift to sprint; release both to walk.
- Uses Enhanced Input. The controller creates a Boolean SprintAction and Shift mapping when none are assigned. Custom BP SprintAction / SprintMappingContext can replace these (map that action in the custom context, with hold-style rather than toggle triggers).
- In the player BP, select Character Movement: Max Walk Speed controls walking (native default 250 cm/s); Sprint Speed controls sprinting (600 cm/s). Existing BP overrides of Max Walk Speed remain in effect, so set it to 250 explicitly if it still shows 500.
- Animation BP: use pawn Get Velocity -> Vector Length XY for the blend-space Speed input. Animation assets and graphs are not modified by this change.
- Sprint intent travels with Character Movement saved moves and is restored during correction replay. Server and client use the same speed settings. Runtime speed changes made only on a client are not synchronized automatically.
- Restart the editor after this C++ change because the character movement component class changed.
- Automation test: CoopDriving.Movement.SprintPrediction checks input flags, speed decoding, move separation and pooled-move reset.
