// Report per-function body bytes and their address-set union for a Ghidra program.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSet;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;

public class MeasureFunctionBodyUnion extends GhidraScript {
    @Override
    public void run() throws Exception {
        var iterator = currentProgram.getFunctionManager().getFunctions(true);
        var union = new AddressSet();
        long functions = 0, individualBytes = 0;
        while (iterator.hasNext()) {
            var function = iterator.next();
            functions++;
            individualBytes += function.getBody().getNumAddresses();
            union.add(function.getBody());
        }
        long unionBytes = union.getNumAddresses();
        var rows = new ArrayList<String>();
        rows.add("functions\tindividual_body_bytes_sum\tunique_body_address_bytes\toverlap_bytes");
        rows.add(functions + "\t" + individualBytes + "\t" + unionBytes + "\t" + (individualBytes - unionBytes));
        Files.write(Path.of(getScriptArgs()[0]), rows);
        println("FUNCTIONS=" + functions + " INDIVIDUAL_BODY_BYTES=" + individualBytes +
                " UNIQUE_BODY_ADDRESS_BYTES=" + unionBytes + " OVERLAP_BYTES=" + (individualBytes - unionBytes));
    }
}
