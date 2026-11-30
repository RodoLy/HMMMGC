package io.github.rodoly.hmmmgc;

import android.content.ContentResolver;
import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.provider.OpenableColumns;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * Copies an HD texture pack the player has on the phone (a folder, or a .zip) into the player's
 * folder's texture_replacements, where the game reads the packs made for Dolphin when HD textures
 * are on (shared/settings.h). The app's folder is its own, where no file manager puts files, so
 * this is how a pack gets there. Each pack goes into a folder named after it, which a pack chosen
 * again replaces.
 *
 * Copia un paquete de texturas HD que el jugador tiene en el celular (una carpeta o un .zip) a la
 * carpeta texture_replacements de la carpeta del jugador, donde el juego lee los paquetes hechos
 * para Dolphin. Cada paquete va en una carpeta con su nombre, que el mismo paquete elegido otra vez
 * reemplaza.
 */
final class HdTextures {
    /** What the copy says as it goes, and when it is done: on the UI thread or not, the caller's. */
    interface Progress {
        void copied(int files);
    }

    private HdTextures() {}

    /** The folder where the game reads the packs (shared/settings.h's HD_TEXTURES_FOLDER). */
    static File folder(Context context) {
        return new File(Storage.playerFolder(context), "texture_replacements");
    }

    /** Copies the tree the player chose; gives how many files it copied. */
    static int copyFolder(Context context, Uri tree, Progress progress) throws IOException {
        ContentResolver resolver = context.getContentResolver();
        String root = DocumentsContract.getTreeDocumentId(tree);
        String name = displayName(resolver, DocumentsContract.buildDocumentUriUsingTree(tree, root), "pack");
        File pack = freshPackFolder(context, name);
        int[] files = {0};
        try {
            copyChildren(resolver, tree, root, pack, files, progress);
        } catch (IOException | RuntimeException e) {
            delete(pack);  // no half pack
            throw e;
        }
        return files[0];
    }

    /** Unpacks the .zip the player chose; gives how many files it copied. */
    static int copyZip(Context context, Uri zip, Progress progress) throws IOException {
        ContentResolver resolver = context.getContentResolver();
        String name = displayName(resolver, zip, "pack.zip");
        if (name.toLowerCase().endsWith(".zip")) {
            name = name.substring(0, name.length() - 4);
        }
        File pack = freshPackFolder(context, name);
        try {
            return unzip(resolver, zip, pack, progress);
        } catch (IOException | RuntimeException e) {
            delete(pack);  // no half pack
            throw e;
        }
    }

    private static int unzip(ContentResolver resolver, Uri zip, File pack, Progress progress) throws IOException {
        String packPath = pack.getCanonicalPath() + File.separator;
        int files = 0;
        try (InputStream in = resolver.openInputStream(zip);
                ZipInputStream entries = new ZipInputStream(in)) {
            for (ZipEntry entry; (entry = entries.getNextEntry()) != null; ) {
                File target = new File(pack, entry.getName());
                // No entry may write outside the pack's folder ("../" in its name).
                if (!target.getCanonicalPath().startsWith(packPath)) {
                    throw new IOException("an entry outside the pack: " + entry.getName());
                }
                if (entry.isDirectory()) {
                    target.mkdirs();
                    continue;
                }
                target.getParentFile().mkdirs();
                try (OutputStream out = new FileOutputStream(target)) {
                    copy(entries, out);
                }
                progress.copied(++files);
            }
        }
        if (files == 0) {
            throw new IOException("the .zip has no files");
        }
        return files;
    }

    /** The pack's folder, empty: what a pack of the same name left before is deleted. */
    private static File freshPackFolder(Context context, String name) throws IOException {
        String safe = name.replaceAll("[\\\\/:*?\"<>|]", "_").trim();
        if (safe.isEmpty() || safe.equals(".") || safe.equals("..")) {
            safe = "pack";
        }
        File pack = new File(folder(context), safe);
        delete(pack);
        if (!pack.mkdirs()) {
            throw new IOException("could not make " + pack);
        }
        return pack;
    }

    private static void copyChildren(ContentResolver resolver, Uri tree, String parent, File into, int[] files,
            Progress progress) throws IOException {
        Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, parent);
        String[] columns = {
            DocumentsContract.Document.COLUMN_DOCUMENT_ID,
            DocumentsContract.Document.COLUMN_DISPLAY_NAME,
            DocumentsContract.Document.COLUMN_MIME_TYPE,
        };
        try (Cursor cursor = resolver.query(children, columns, null, null, null)) {
            if (cursor == null) {
                throw new IOException("the folder could not be read");
            }
            while (cursor.moveToNext()) {
                String id = cursor.getString(0);
                String name = cursor.getString(1).replaceAll("[\\\\/]", "_");
                File target = new File(into, name);
                if (DocumentsContract.Document.MIME_TYPE_DIR.equals(cursor.getString(2))) {
                    target.mkdirs();
                    copyChildren(resolver, tree, id, target, files, progress);
                    continue;
                }
                try (InputStream in = resolver.openInputStream(DocumentsContract.buildDocumentUriUsingTree(tree, id));
                        OutputStream out = new FileOutputStream(target)) {
                    if (in == null) {
                        throw new IOException("could not read " + name);
                    }
                    copy(in, out);
                }
                progress.copied(++files[0]);
            }
        }
    }

    private static String displayName(ContentResolver resolver, Uri uri, String fallback) {
        try (Cursor cursor = resolver.query(uri, new String[] {OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (cursor != null && cursor.moveToFirst() && cursor.getString(0) != null) {
                return cursor.getString(0);
            }
        } catch (RuntimeException e) {
            // A provider that does not say: the fallback.
        }
        return fallback;
    }

    private static void copy(InputStream in, OutputStream out) throws IOException {
        byte[] buffer = new byte[1 << 16];
        for (int count; (count = in.read(buffer)) > 0; ) {
            out.write(buffer, 0, count);
        }
    }

    private static void delete(File file) {
        File[] inside = file.listFiles();
        if (inside != null) {
            for (File each : inside) {
                delete(each);
            }
        }
        file.delete();
    }
}
