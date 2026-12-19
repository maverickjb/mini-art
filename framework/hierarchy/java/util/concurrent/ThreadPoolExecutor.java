package java.util.concurrent;

/** Hierarchy stub for framework.dex; method bodies are not used by mini-art. */
public class ThreadPoolExecutor extends AbstractExecutorService {
    int nThreads;
    ThreadFactory factory;

    public ThreadPoolExecutor() {
    }

    public void execute(Runnable command) {
        if (command != null) {
            command.run();
        }
    }
}
