import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
public class InspectComputedCallReferences extends GhidraScript {
 public void run() throws Exception {
  long[] sites={0x8c01003eL,0x8c01006eL,0x8c010078L,0x8c0100c4L,0x8c0161b4L,0x8c03e322L}; var rows=new ArrayList<String>();
  var fm=currentProgram.getFunctionManager();
  for(long v:sites){Address a=currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(v);var i=currentProgram.getListing().getInstructionAt(a);rows.add(a+"\t"+i);for(var r:currentProgram.getReferenceManager().getReferencesFrom(a)){var f=fm.getFunctionAt(r.getToAddress());rows.add("  "+r.getToAddress()+"\t"+r.getReferenceType()+"\tentry="+(f==null?"":f.getEntryPoint()));}}
  Files.write(Path.of(getScriptArgs()[0]),rows);
 }
}
