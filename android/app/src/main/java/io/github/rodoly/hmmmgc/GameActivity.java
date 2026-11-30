package io.github.rodoly.hmmmgc;

import android.content.ClipData;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.widget.Toast;

import dev.encounter.aurora.AuroraSurface;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

import java.io.IOException;

/**
 * The game: SDL's activity, which loads libmain.so (the game compiled for Android on the player's
 * computer) and calls its SDL_main with the arguments below, as the native runtime takes them on a
 * computer. It draws on aurora's surface, which tells aurora when the window can be drawn on.
 *
 * El juego: la actividad de SDL, que carga libmain.so y llama a su SDL_main con estos argumentos.
 */
public class GameActivity extends SDLActivity {
    // Android's pickers for an HD texture pack (far from SDL's own file dialogs' request codes).
    private static final int CHOOSE_TEXTURE_FOLDER = 0x4854_0001;
    private static final int CHOOSE_TEXTURE_ZIP = 0x4854_0002;

    /** Called by the launcher (runtime/src/android_app.cpp): the picker for a pack's folder. */
    public void chooseHdTextureFolder() {
        runOnUiThread(() -> startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), CHOOSE_TEXTURE_FOLDER));
    }

    /** Called by the launcher (runtime/src/android_app.cpp): the picker for a pack's .zip. */
    public void chooseHdTextureZip() {
        runOnUiThread(() -> {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("application/zip");
            // Some file managers give a .zip another type.
            intent.putExtra(Intent.EXTRA_MIME_TYPES,
                    new String[] {"application/zip", "application/x-zip-compressed", "application/octet-stream"});
            startActivityForResult(intent, CHOOSE_TEXTURE_ZIP);
        });
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);  // SDL's file dialogs
        if ((request == CHOOSE_TEXTURE_FOLDER || request == CHOOSE_TEXTURE_ZIP) && result == RESULT_OK
                && data != null && data.getData() != null) {
            copyTextures(data.getData(), request == CHOOSE_TEXTURE_ZIP);
        }
    }

    /**
     * Copies the chosen pack on a thread of its own (a pack can have thousands of files); what it
     * does is said over the launcher, which the player can go on using meanwhile.
     */
    private void copyTextures(Uri chosen, boolean zip) {
        say(getString(R.string.textures_copying));
        new Thread(() -> {
            long[] lastSaid = {System.currentTimeMillis()};
            HdTextures.Progress progress = files -> {
                long now = System.currentTimeMillis();
                if (now - lastSaid[0] > 3000) {
                    lastSaid[0] = now;
                    say(getString(R.string.textures_copying_count, files));
                }
            };
            try {
                int files = zip ? HdTextures.copyZip(this, chosen, progress)
                                : HdTextures.copyFolder(this, chosen, progress);
                say(getString(R.string.textures_copied, files));
            } catch (IOException | RuntimeException e) {
                say(getString(R.string.textures_not_copied));
            }
        }, "copy-textures").start();
    }

    private void say(String text) {
        runOnUiThread(() -> Toast.makeText(this, text, Toast.LENGTH_LONG).show());
    }

    /**
     * Called by the game (runtime/src/android_app.cpp, the F10 menu's "Send the log") on its own
     * thread: Android's share sheet with native.log, which LogProvider lets the chosen app read.
     */
    public void shareLog() {
        runOnUiThread(() -> {
            Intent send = new Intent(Intent.ACTION_SEND);
            send.setType("text/plain");
            send.putExtra(Intent.EXTRA_STREAM, LogProvider.LOG);
            send.putExtra(Intent.EXTRA_SUBJECT, "Harvest Moon MM native.log");
            send.setClipData(ClipData.newRawUri("native.log", LogProvider.LOG));
            send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            startActivity(Intent.createChooser(send, getString(R.string.send_log)));
        });
    }

    @Override
    protected String[] getLibraries() {
        return new String[] {"main"};
    }

    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new AuroraSurface(context);
    }

    @Override
    protected String[] getArguments() {
        return new String[] {
            "--disc", Storage.disc(this).getPath(),
            "--user-folder", Storage.playerFolder(this).getPath(),
            // A phone that is slow to draw the first frames is not a game that stopped.
            "--watchdog", "0",
        };
    }
}
