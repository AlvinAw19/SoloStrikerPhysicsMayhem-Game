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

### Second Core Mechanics

3. **Time Rewind**:
  - Provides a second chance for the player to undo recent actions.
  - Hold R to rewind time by up to 5 seconds.
  - During rewind, the player, the ball, and enemy positions are reversed based on historical data stored every frame.
  - Useful for correcting missed shots, avoiding danger, or repositioning.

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
