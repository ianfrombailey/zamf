// lists the "Bad Instruction" error marks with the instruction word and the function they are in.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Bookmark;
import ghidra.program.model.listing.BookmarkType;
import java.util.Iterator;

public class BadInstructions extends GhidraScript {
    @Override
    public void run() throws Exception {
        Iterator<Bookmark> it = currentProgram.getBookmarkManager().getBookmarksIterator(BookmarkType.ERROR);
        while (it.hasNext()) {
            Bookmark mark = it.next();
            if (!mark.getCategory().equals("Bad Instruction")) continue;
            var f = getFunctionContaining(mark.getAddress());
            println(String.format("%s  %08x  op %d  %s", mark.getAddress(), getInt(mark.getAddress()), (getInt(mark.getAddress()) >>> 26) & 63,
                f == null ? "-" : f.getName()));
        }
    }
}
