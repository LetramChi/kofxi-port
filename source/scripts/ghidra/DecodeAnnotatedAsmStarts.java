// Check versioned ASM-backed starts that remained undefined after auto-analysis.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;

public class DecodeAnnotatedAsmStarts extends GhidraScript {
    private static class Candidate {
        String address, name, result;
        Address ghidraAddress;
        Candidate(String address, String name, Address ghidraAddress) {
            this.address = address; this.name = name; this.ghidraAddress = ghidraAddress;
        }
    }

    private long bodyBytes(Function function) {
        var units = currentProgram.getListing().getCodeUnits(function.getBody(), true);
        long bytes = 0; while (units.hasNext()) bytes += units.next().getLength();
        return bytes;
    }

    @Override
    public void run() throws Exception {
        var candidates = new ArrayList<Candidate>();
        for (String line : Files.readAllLines(Path.of(getScriptArgs()[0]))) {
            if (line.isBlank()) continue;
            String[] p = line.split("\t", 2);
            Address a = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(Long.decode(p[0]));
            candidates.add(new Candidate(p[0], p.length > 1 ? p[1] : "", a));
        }
        int tx = currentProgram.startTransaction("Decode ASM-backed annotated starts");
        try {
            for (Candidate c : candidates) {
                if (!disassemble(c.ghidraAddress)) { c.result = "decode_failed"; continue; }
                if (currentProgram.getListing().getInstructionAt(c.ghidraAddress) == null) {
                    c.result = "still_not_instruction"; continue;
                }
                var fm = currentProgram.getFunctionManager();
                if (fm.getFunctionAt(c.ghidraAddress) != null) { c.result = "already_function_entry"; continue; }
                if (fm.getFunctionContaining(c.ghidraAddress) != null) { c.result = "inside_fresh_function"; continue; }
                String name = c.name.isBlank() ? "FUN_" + Long.toHexString(c.ghidraAddress.getOffset()) : c.name;
                try {
                    Function function = createFunction(c.ghidraAddress, name);
                    c.result = function == null ? "create_failed_null" : "decoded_annotated_start";
                } catch (Exception exception) {
                    c.result = "create_failed_" + exception.getClass().getSimpleName();
                }
            }
        } finally { currentProgram.endTransaction(tx, true); }

        var rows = new ArrayList<String>();
        rows.add("# address\tannotated_name\tclassification\tbody_bytes");
        var fm = currentProgram.getFunctionManager();
        for (Candidate c : candidates) {
            Function function = fm.getFunctionAt(c.ghidraAddress);
            long bytes = "decoded_annotated_start".equals(c.result) && function != null ? bodyBytes(function) : 0;
            rows.add(c.address + "\t" + c.name + "\t" + c.result + "\t" + (bytes == 0 ? "" : Long.toString(bytes)));
        }
        Files.write(Path.of(getScriptArgs()[1]), rows);
        println("CHECKED_ASM_BACKED_STARTS=" + candidates.size());
    }
}
