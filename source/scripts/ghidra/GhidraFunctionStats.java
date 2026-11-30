// Export addresses, names and current Ghidra function-body byte counts.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;

public class GhidraFunctionStats extends GhidraScript {
    @Override
    public void run() throws Exception {
        var iterator = currentProgram.getFunctionManager().getFunctions(true);
        var listing = currentProgram.getListing();
        var rows = new ArrayList<String>();
        rows.add("# Fresh Ghidra headless analysis; address, name, body bytes");
        rows.add("# address\tname\tbody_bytes");
        long count = 0, totalBytes = 0;
        while (iterator.hasNext()) {
            Function function = iterator.next();
            var codeUnits = listing.getCodeUnits(function.getBody(), true);
            long bytes = 0;
            while (codeUnits.hasNext()) bytes += codeUnits.next().getLength();
            count++;
            totalBytes += bytes;
            rows.add(String.format("0x%08x\t%s\t%d", function.getEntryPoint().getOffset(),
                function.getName(), bytes));
        }
        Files.write(Path.of(getScriptArgs()[0]), rows);
        println("FUNCTION_COUNT=" + count + " BODY_BYTES=" + totalBytes +
            " LANGUAGE=" + currentProgram.getLanguageID() + " BLOCK_START=" +
            currentProgram.getMemory().getBlocks()[0].getStart());
    }
}
