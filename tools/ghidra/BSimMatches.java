// queries every function in [lo,hi) (default all) against a bsim database and writes the nearest matches from
// other executables: BSimMatches.java <bsim url> <out tsv> [similarity] [significance] [lo hi]
// columns: address, size, match executable md5, match repository, match address, match name, similarity,
// significance. functions are signed in batches with the parallel decompiler.
import ghidra.app.script.GhidraScript;
import ghidra.features.bsim.query.*;
import ghidra.features.bsim.query.description.*;
import ghidra.features.bsim.query.protocol.*;
import ghidra.program.model.listing.Function;
import java.io.*;
import java.util.*;

public class BSimMatches extends GhidraScript {
    private static final int BATCH = 400;
    private static final int MATCHES_PER_FUNC = 3;

    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        double sim = a.length > 2 ? Double.parseDouble(a[2]) : 0.7;
        double signif = a.length > 3 ? Double.parseDouble(a[3]) : 0.0;
        long lo = a.length > 5 ? Long.parseLong(a[4], 16) : 0, hi = a.length > 5 ? Long.parseLong(a[5], 16) : Long.MAX_VALUE;
        String self = currentProgram.getExecutableMD5();

        List<Function> funcs = new ArrayList<>();
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            long e = f.getEntryPoint().getOffset();
            if (e >= lo && e < hi && !f.isThunk() && !f.isExternal())
                funcs.add(f);
        }
        Map<Long, Long> sizes = new HashMap<>();
        for (Function f : funcs)
            sizes.put(f.getEntryPoint().getOffset(), f.getBody().getNumAddresses());

        int matched = 0;
        try (FunctionDatabase db = BSimClientFactory.buildClient(BSimClientFactory.deriveBSimURL(a[0]), false);
             PrintWriter out = new PrintWriter(new BufferedWriter(new FileWriter(a[1])))) {
            if (!db.initialize())
                throw new IOException(db.getLastError().message);
            out.println("address\tsize\tmatch_md5\tmatch_repository\tmatch_address\tmatch_name\tsimilarity\tsignificance");
            for (int i = 0; i < funcs.size(); i += BATCH) {
                monitor.checkCancelled();
                List<Function> batch = funcs.subList(i, Math.min(funcs.size(), i + BATCH));
                GenSignatures gen = new GenSignatures(false);
                try {
                    gen.setVectorFactory(db.getLSHVectorFactory());
                    gen.openProgram(currentProgram, null, null, null, null, null);
                    gen.scanFunctions(batch.iterator(), batch.size(), monitor);
                    QueryNearest q = new QueryNearest();
                    q.manage = gen.getDescriptionManager();
                    q.max = MATCHES_PER_FUNC + 1;
                    q.thresh = sim;
                    q.signifthresh = signif;
                    ResponseNearest resp = q.execute(db);
                    if (resp == null)
                        throw new IOException(db.getLastError().message);
                    for (SimilarityResult r : resp.result) {
                        long addr = r.getBase().getAddress();
                        int n = 0;
                        for (SimilarityNote note : r) {
                            FunctionDescription m = note.getFunctionDescription();
                            ExecutableRecord exe = m.getExecutableRecord();
                            if (exe.getMd5().equals(self) || n >= MATCHES_PER_FUNC)
                                continue;
                            out.printf("%08x\t%d\t%s\t%s\t%08x\t%s\t%.4f\t%.2f%n", addr, sizes.getOrDefault(addr, 0L),
                                exe.getMd5(), exe.getRepository() + (exe.getPath() == null ? "" : exe.getPath()), m.getAddress(), m.getFunctionName(),
                                note.getSimilarity(), note.getSignificance());
                            if (n++ == 0)
                                matched++;
                        }
                    }
                }
                finally {
                    gen.dispose();
                }
                out.flush();
                println(String.format("%d/%d functions, %d matched", Math.min(funcs.size(), i + BATCH), funcs.size(), matched));
            }
        }
    }
}
