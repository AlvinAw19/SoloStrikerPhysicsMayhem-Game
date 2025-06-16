# SportsGame

## Controls

1. **Left Click** - Kick the ball.  
  - If the player is within the Precision Strike Zone (within 2500 units of the goal), this will trigger a slow-motion Quick Time Event (QTE).  
  - During QTE, press **Left Click again** to stop the oscillating accuracy bar and launch the ball based on precision (Stopping under Green Area are will lead to a powerful, curve, upwards shot and Orange area will lead to a soft ineffective impulse).

2. **Caps Lock** - Power Kick (only available after collecting a power-up).  
  - When activated (indicated by an orange glow around the player), Pressing Caps Lock launches the ball with powerful shot that interacts with enemies using physics.

3 **R Key** - Time Rewind (unlimited use)
  - Allows the player to rewind gameplay by up to 5 seconds.
  - Rewinds the position and state of the player, enemies, and the ball simultaneously.
  - Useful for undoing a missed shot, escaping danger, or reattempting a better move.

---

## Mechanics & Features

### Core Mechanics

1. **Precision Strike System**:  
  - If the player is near the goal (within 2500 units), a special precision mode is triggered when kicking the ball.
  - Time slows down and an oscillating accuracy meter appears.
  - A second click determines the shot's power. If timed perfectly within the sweet spot, the ball will launch with maximum curl toward the goal.
  - Missing the sweet spot results in a weak, ineffective shot.

2. **Power-Up Items**:  
  - Scattered around the stadium (some on the ground, others accessible via jump pads).
  - Picking one up activates the Power Kick ability, shown by an orange visual effect on the player.
  - While active, pressing **Caps Lock** performs a Power Kick:
    - Launches the ball with extreme force.
    - Any enemies in the path are knocked back with physics-based impulse and their gravity is temporarily disabled.

---

### Physics Mechanics

1. **Jump Pads**:  
  - Built with physics constraints using spring components.
  - When a player stands on the pad, the spring automatically compresses and then releases, launching the player upward toward higher level platforms to collect power up items.
  - The spring then resets to its original position automatically, simulating a mechanical bounce-back

2. **Power Kick Physics**:  
  - When a Power Kick is activated and the ball strikes enemies in its path, they are hit with a strong impulse force which pushes them backwards.
  - Their gravity is temporarily disabled, causing them to lift off and ragdoll through the air for a short time.
  - After a brief delay, gravity is automatically re-enabled, allowing enemies to fall back down and recover naturally.

---

### UI Elements

1. **Main Menu UI**:  
  - Custom background image and logo created with OpenArt AI.
  - Static Title Text

2. **In-Game UI**
  1. **Power Kick Countdown**:  
    - A radial slider shows the remaining duration of the power-up ability.

  2. **Precision Strike Meter**:  
    - An oscillating progress bar appears during precision strike Quick Time Event (QTE) to help time your shot.

  3. **Goal Distance Indicator**:  
    - A text label shows the distance to the nearest goal.
    - Lets the player know whether they are eligible for a precision strike.

---

### AI Elements

1. **Navigation System**:  
  - A fully functional NavMesh is included, with custom pathing costs set to avoid inaccessible areas.
  - AI enemies can find and follow paths intelligently.

2. **Jump Points**:  
  - Certain paths include jump links, allowing AI enemies to traverse gaps and reach elevated platforms.

3. **Enemy New Behavior - Shoot Ball**:
  - Shoot the Ball toward the nearest goal if in position and is within distance threshold.

---

### Second Core Mechanics

1. **Time Rewind**:
  - Provides a second chance for the player to undo recent actions.
  - Hold R to rewind time by up to 5 seconds.
  - During rewind, the player, the ball, and enemy positions are reversed based on historical data stored every frame.
  - Useful for correcting missed shots, avoiding danger, or repositioning.

---

### New AI Behaviour

1. **Enemy New Behavior - Shoot Ball**:
  - Enemy can now Shoot the Ball toward the nearest goal if in position and is within distance threshold.

---

### Saving and Loading
1. Player Data (ASportsGameCharacter):
The system remembers the player's kick strength via PlayerKickPower and maintains any gameplay upgrades. The PlayerCurrentKickCooldown value is also preserved to ensure balanced gameplay upon reload.

2. Game State (ASportsGameState):
The player's score is saved using SavedPlayerScore, while the opponent's score is saved using SavedEnemyScore.

3. Trapdoor State (ATrapdoor):
The positions and rotations of both the left and right trapdoors are stored using TrapdoorLeftDoorTransforms and TrapdoorRightDoorTransforms. The activation state of their physics simulation is tracked with TrapdoorPhysicsStates, ensuring their behavior is restored accurately.

4. Enemy State (AEnemy):
Enemy positions and rotations are preserved using EnemyLocations and EnemyRotations. The ragdoll state of each enemy is saved via EnemyRagdollStates, while EnemyMeshLocations and EnemyMeshVelocities maintain the precise mesh positions and movement to retain ragdoll accuracy during rewinds or loads.

5. Ball State (ABall):
The ball's current position and velocity are saved with BallLocation and BallVelocity, ensuring consistent physics behavior. The special power kick state is preserved via bBallIsPowerKicked, and the remaining effect duration is stored in BallPowerKickTimeRemaining.

6. Environmental State (AActor):
The positions of ground objects are saved using GroundActorTransforms. Surface-related effects, such as ice or fire, are maintained via GroundFrostValues.

7. Player Power-Up State (ASportsGameCharacter):
If the player had an active power kick, this is saved with bHasPowerKickSaved. The time remaining for the effect is stored with PowerKickRemainingTimeSaved, and the associated glow effect is preserved with PowerGlowColorSaved. Additionally, the system remembers whether the power kick timer was active (bIsPowerKickTimerActiveSaved) and stores the original total duration via PowerKickTotalTimeSaved.

---

### Dynamic Material
  The Fire Ground effect is a dynamic material applied to nearby floors (with its actor tagged with
  "Ice") when the player collects a power up item and has the power kick ability. When active, it
  causes the floor tiles near the player to visually transform, switching from a normal ground, or an icy
  ground to a scorched, fire, red burned surface, leaving a burning trail.

---

### Niagara Particle Effect

1. Sprint Ghost Trail: 
Activated during sprinting, leaves behind ghost-like afterimages of the player to indicate high speed.

2. Power Up Fire Human Torch: 
When a power-up is active, the player is engulfed in flame particles, with orbiting fireballs and enhanced glow.

---
### References
OpenArt AI is used to generate the background images and logo in main menu
Prompt used is cute robots, football game, robots flying around 
https://www.openart.ai

---

Developed with Unreal Engine 5
