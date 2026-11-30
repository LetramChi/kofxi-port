import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.LinkedHashMap;
import java.util.Map;
public class SplitOvermergedFunctions extends GhidraScript {
  public void run() throws Exception {
    Map<Long, AddressSet> bodies=new LinkedHashMap<>();
    for(String line:Files.readAllLines(Path.of(getScriptArgs()[0]))) {
      if(line.isBlank()||line.startsWith("#")) continue;
      String[] p=line.split("\\t"); long entry=Long.decode(p[0]), start=Long.decode(p[1]); int size=Integer.parseInt(p[2]);
      Address a=currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(start);
      Address end=a.add(size-1); bodies.computeIfAbsent(entry,k->new AddressSet()).add(a,end);
    }
    var fm=currentProgram.getFunctionManager();
    for(long owner:new long[]{0x8c04e634L,0x8c0d5ce4L}) {
      Address a=currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(owner);
      Function f=fm.getFunctionAt(a);
      if(f==null) throw new IllegalStateException("missing overmerged root "+a);
      println("REMOVE "+f.getEntryPoint()+" "+f.getBody().getNumAddresses()); fm.removeFunction(f.getEntryPoint());
    }
    for(var e:bodies.entrySet()) {
      Address entry=currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(e.getKey());
      Function f=fm.createFunction("FUN_"+Long.toHexString(e.getKey()),entry,e.getValue(),SourceType.USER_DEFINED);
      if(f==null) throw new IllegalStateException("could not create "+entry);
      println("CREATED "+entry+" bytes="+f.getBody().getNumAddresses());
    }
  }
}
