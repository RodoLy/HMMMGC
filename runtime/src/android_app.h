// What the game asks of the Android app around it (android/app/src/main/java/.../GameActivity.java),
// through JNI. Off Android these do nothing.
//
// Lo que el juego le pide a la app de Android que lo envuelve, por JNI. Fuera de Android no hacen
// nada.
#pragma once

namespace android_app {

// Opens Android's share sheet with native.log, the game's log, which lives in the app's own storage
// where no file manager reaches it: the player can send it by mail, a chat or to a GitHub issue.
void share_log();

// Opens Android's picker for an HD texture pack the player has on the phone: a folder, or a .zip
// when `zip`. The app copies it on a thread of its own into the player's folder's
// texture_replacements (shared/settings.h), saying how it went on the screen; the game reads it
// the next time it opens.
void choose_hd_textures(bool zip);

}  // namespace android_app
