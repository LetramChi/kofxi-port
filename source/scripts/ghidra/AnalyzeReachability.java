// Conservative static reachability: direct-call closure, then closure from all data-referenced entries.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;
import ghidra.util.task.ConsoleTaskMonitor;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;

public class AnalyzeReachability extends GhidraScript {
    private String hex(Address a) { return String.format("0x%08x", a.getOffset()); }

    private Set<Address> closure(Set<Address> seeds, Map<Address, Set<Address>> callees) {
        Set<Address> seen = new HashSet<>(seeds);
        ArrayDeque<Address> queue = new ArrayDeque<>(seeds);
        while (!queue.isEmpty()) {
            for (Address target : callees.getOrDefault(queue.removeFirst(), Set.of())) {
                if (seen.add(target)) queue.addLast(target);
            }
        }
        return seen;
    }

    @Override
    public void run() throws Exception {
        if (getScriptArgs().length < 2) throw new IllegalArgumentException("args: roots_hex output.tsv");
        Set<Address> roots = new TreeSet<>();
        for (String arg : getScriptArgs()[0].split(",")) {
            Address root = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(
                Long.parseUnsignedLong(arg.replaceFirst("^0[xX]", ""), 16));
            roots.add(root);
        }
        var fm = currentProgram.getFunctionManager();
        var listing = currentProgram.getListing();
        var refs = currentProgram.getReferenceManager();
        Map<Address, Function> functions = new HashMap<>();
        Map<Address, Set<Address>> callees = new HashMap<>();
        Map<Address, Long> directCalls = new HashMap<>(), indirectCalls = new HashMap<>();
        Set<Address> addressTaken = new TreeSet<>();
        var it = fm.getFunctions(true);
        while (it.hasNext()) {
            Function f = it.next();
            Address entry = f.getEntryPoint();
            functions.put(entry, f);
            Set<Address> edges = new HashSet<>();
            var instructions = listing.getInstructions(f.getBody(), true);
            while (instructions.hasNext()) {
                var instruction = instructions.next();
                if (!instruction.getFlowType().isCall()) continue;
                boolean computed = instruction.getFlowType().isComputed();
                var counts = computed ? indirectCalls : directCalls;
                counts.put(entry, counts.getOrDefault(entry, 0L) + 1);
                if (computed) continue;
                for (Reference ref : refs.getReferencesFrom(instruction.getAddress())) {
                    if (!ref.getReferenceType().isCall() || ref.getReferenceType().isComputed()) continue;
                    Function target = fm.getFunctionContaining(ref.getToAddress());
                    if (target != null) edges.add(target.getEntryPoint());
                }
            }
            callees.put(entry, edges);
            for (Reference ref : refs.getReferencesTo(entry)) {
                if (ref.getReferenceType().isData()) { addressTaken.add(entry); break; }
            }
        }
        Set<Address> directRoots = new HashSet<>();
        for (Address root : roots) if (functions.containsKey(root)) directRoots.add(root);
        Set<Address> direct = closure(directRoots, callees);
        Set<Address> liveSeeds = new HashSet<>(directRoots); liveSeeds.addAll(addressTaken);
        Set<Address> live = closure(liveSeeds, callees);
        long totalBytes=0,directBytes=0,liveBytes=0,indirectBytes=0,unreferencedBytes=0,totalIndirectCalls=0;
        for (var entry : functions.entrySet()) {
            long size=entry.getValue().getBody().getNumAddresses(); totalBytes+=size;
            if (direct.contains(entry.getKey())) directBytes+=size;
            if (live.contains(entry.getKey())) liveBytes+=size;
            if (live.contains(entry.getKey()) && !direct.contains(entry.getKey())) indirectBytes+=size;
            if (!live.contains(entry.getKey())) unreferencedBytes+=size;
            totalIndirectCalls+=indirectCalls.getOrDefault(entry.getKey(),0L);
        }
        var output = new ArrayList<String>();
        output.add("# root_addresses="+String.join(",",roots.stream().map(a->hex(a)).toList()));
        output.add("# functions="+functions.size()+" direct_functions="+direct.size()+" address_taken_functions="+addressTaken.size()+" live_functions="+live.size()+" address_taken_only_functions="+(live.size()-direct.size())+" not_reached_functions="+(functions.size()-live.size())+" total_body_bytes="+totalBytes+" direct_body_bytes="+directBytes+" live_body_bytes="+liveBytes+" address_taken_only_body_bytes="+indirectBytes+" not_reached_body_bytes="+unreferencedBytes+" computed_call_sites="+totalIndirectCalls);
        output.add("address\tname\tbody_bytes\tdirect_reachable\taddress_taken\tpotentially_live\taddress_taken_only\tdirect_call_edges\tcomputed_call_sites");
        var ordered = new ArrayList<>(functions.keySet()); ordered.sort(Comparator.comparingLong(Address::getOffset));
        for (Address entry : ordered) {
            Function f=functions.get(entry); boolean d=direct.contains(entry), l=live.contains(entry);
            output.add(hex(entry)+"\t"+f.getName()+"\t"+f.getBody().getNumAddresses()+"\t"+d+"\t"+addressTaken.contains(entry)+"\t"+l+"\t"+(l&&!d)+"\t"+callees.getOrDefault(entry,Set.of()).size()+"\t"+indirectCalls.getOrDefault(entry,0L));
        }
        Files.write(Path.of(getScriptArgs()[1]), output);
        println(output.get(1));
    }
}
