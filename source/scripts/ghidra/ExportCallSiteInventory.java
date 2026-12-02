// Export function coverage and SH-4 call sites, including unresolved/computed calls.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Instruction;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;

public class ExportCallSiteInventory extends GhidraScript {
    private String hex(Address address) {
        return String.format("0x%08x", address.getOffset());
    }

    @Override
    public void run() throws Exception {
        var fm = currentProgram.getFunctionManager();
        var listing = currentProgram.getListing();
        var rows = new ArrayList<String>();
        rows.add("# row_type\tcaller_entry\tcaller_name\tcall_site\tflow_kind\traw_target\tresolved_function\tresolution");
        var functions = fm.getFunctions(true);
        long functionCount = 0, callCount = 0;
        var referenceManager = currentProgram.getReferenceManager();
        while (functions.hasNext()) {
            var function = functions.next();
            functionCount++;
            String caller = hex(function.getEntryPoint());
            rows.add("function\t" + caller + "\t" + function.getName() + "\t\t\t\t\tcovered");
            var instructions = listing.getInstructions(function.getBody(), true);
            while (instructions.hasNext()) {
                Instruction instruction = instructions.next();
                if (!instruction.getFlowType().isCall()) continue;
                if (instruction.getFlowType().isComputed()) {
                    rows.add("call\t" + caller + "\t" + function.getName() + "\t" +
                        hex(instruction.getAddress()) + "\tcomputed_indirect\t\t\tno_static_target");
                    callCount++;
                    continue;
                }
                int refs = 0;
                for (var reference : referenceManager.getReferencesFrom(instruction.getAddress())) {
                    if (!reference.getReferenceType().isCall()) continue;
                    if (reference.getReferenceType().isComputed()) continue;
                    refs++;
                    Address target = reference.getToAddress();
                    var destination = fm.getFunctionContaining(target);
                    String resolution = destination == null ? "unresolved" : "known_function";
                    String resolved = destination == null ? "" : hex(destination.getEntryPoint());
                    rows.add("call\t" + caller + "\t" + function.getName() + "\t" +
                        hex(instruction.getAddress()) + "\tdirect\t" + hex(target) + "\t" +
                        resolved + "\t" + resolution);
                    callCount++;
                }
                if (refs == 0) {
                    rows.add("call\t" + caller + "\t" + function.getName() + "\t" +
                        hex(instruction.getAddress()) + "\tcomputed_or_unresolved\t\t\tno_static_target");
                    callCount++;
                }
            }
        }
        Files.write(Path.of(getScriptArgs()[0]), rows);
        println("FUNCTIONS=" + functionCount + " CALL_SITES=" + callCount);
    }
}
