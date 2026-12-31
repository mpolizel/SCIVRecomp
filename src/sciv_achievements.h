/* Recomp Achievements (RecompLauncher). See sciv_achievements.c. */
#ifndef SCIV_ACHIEVEMENTS_H
#define SCIV_ACHIEVEMENTS_H
void ScivAchStart(void);        /* the game itself starts (not the menu, not the setup) */
void ScivAchFrame(void);        /* after every game frame */
void ScivAchStateLoaded(void);  /* a save state or rewind changed the game's memory */
void ScivAchStop(void);
#endif
