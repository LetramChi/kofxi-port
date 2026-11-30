// Preserve exact AddressSets for independently measured entry points.
import ghidra.app.script.GhidraScript;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.security.MessageDigest;
import java.util.HexFormat;

public class ExportFunctionBodyRanges extends GhidraScript {
    @Override
    public void run() throws Exception {
        var rows = new ArrayList<String>();
        rows.add("# language=" + currentProgram.getLanguageID() + " image_base=" + currentProgram.getImageBase());
        for (var block : currentProgram.getMemory().getBlocks()) {
            String hash = "uninitialized";
            if (block.isInitialized()) {
                var digest = MessageDigest.getInstance("SHA-256");
                for (long offset = 0; offset < block.getSize();) {
                    byte[] chunk = new byte[(int)Math.min(65536L, block.getSize() - offset)];
                    if (currentProgram.getMemory().getBytes(block.getStart().add(offset), chunk) != chunk.length)
                        throw new IllegalStateException("Incomplete block read");
                    digest.update(chunk);
                    offset += chunk.length;
                }
                hash = HexFormat.of().formatHex(digest.digest());
            }
            rows.add(String.format("# block\t%s\t0x%08x\t0x%08x\t%d\t%s",
                block.getName(), block.getStart().getOffset(), block.getEnd().getOffset(), block.getSize(), hash));
        }
        rows.add("# entry\tname\tstart\tend_inclusive\tlength");
        var functions = currentProgram.getFunctionManager().getFunctions(true);
        int rangeCount = 0;
        while (functions.hasNext()) {
            var function = functions.next();
            var ranges = function.getBody().getAddressRanges();
            while (ranges.hasNext()) {
                var range = ranges.next();
                rangeCount++;
                rows.add(String.format("0x%08x\t%s\t0x%08x\t0x%08x\t%d",
                    function.getEntryPoint().getOffset(), function.getName(),
                    range.getMinAddress().getOffset(), range.getMaxAddress().getOffset(), range.getLength()));
            }
        }
        Files.write(Path.of(getScriptArgs()[0]), rows);
        println("EXPORTED_BODY_RANGES=" + rangeCount);
    }
}
