// Classify old function annotations against fresh Ghidra code and restore
// instruction-aligned starts not owned by another function. Run only in a
// disposable copy of the analysis project.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;

public class ReconcileAnnotatedFunctionStarts extends GhidraScript {
    private static class Candidate {
        String address;
        String name;
        Address ghidraAddress;
        String category;
        Candidate(String address, String name, Address ghidraAddress, String category) {
            this.address = address; this.name = name; this.ghidraAddress = ghidraAddress;
            this.category = category;
        }
    }

    private long bodyBytes(Function function) {
        var units = currentProgram.getListing().getCodeUnits(function.getBody(), true);
        long bytes = 0;
        while (units.hasNext()) bytes += units.next().getLength();
        return bytes;
    }

    @Override
    public void run() throws Exception {
        var fm = currentProgram.getFunctionManager();
        var candidates = new ArrayList<Candidate>();
        for (String line : Files.readAllLines(Path.of(getScriptArgs()[0]))) {
            if (line.isBlank()) continue;
            String[] parts = line.split("\t", 2);
            Address address = currentProgram.getAddressFactory().getDefaultAddressSpace()
                .getAddress(Long.decode(parts[0]));
            String name = parts.length > 1 ? parts[1] : "";
            String category;
            if (currentProgram.getListing().getInstructionAt(address) == null) {
                category = "not_instruction";
            } else if (fm.getFunctionAt(address) != null) {
                category = "already_function_entry";
            } else if (fm.getFunctionContaining(address) != null) {
                category = "inside_fresh_function";
            } else {
                category = "restored_annotation_start";
            }
            candidates.add(new Candidate(parts[0], name, address, category));
        }

        int transaction = currentProgram.startTransaction("Reconcile annotated function starts");
        try {
            for (Candidate candidate : candidates) {
                if (!candidate.category.equals("restored_annotation_start")) continue;
                String name = candidate.name.isBlank()
                    ? "FUN_" + Long.toHexString(candidate.ghidraAddress.getOffset())
                    : candidate.name;
                try {
                    Function function = createFunction(candidate.ghidraAddress, name);
                    if (function == null) candidate.category = "restore_failed_null";
                } catch (Exception exception) {
                    candidate.category = "restore_failed_" + exception.getClass().getSimpleName();
                }
            }
        } finally {
            currentProgram.endTransaction(transaction, true);
        }

        var output = new ArrayList<String>();
        output.add("# address\tannotated_name\tclassification\tbody_bytes");
        for (Candidate candidate : candidates) {
            Function function = fm.getFunctionAt(candidate.ghidraAddress);
            String bytes = candidate.category.equals("restored_annotation_start") && function != null
                ? Long.toString(bodyBytes(function)) : "";
            output.add(candidate.address + "\t" + candidate.name + "\t" + candidate.category + "\t" + bytes);
        }
        Files.write(Path.of(getScriptArgs()[1]), output);
        println("RECONCILED=" + candidates.size());
    }
}
