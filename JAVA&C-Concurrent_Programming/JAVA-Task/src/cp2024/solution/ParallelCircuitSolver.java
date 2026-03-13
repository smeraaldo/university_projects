package cp2024.solution;

import cp2024.circuit.*;

import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

public class ParallelCircuitSolver implements CircuitSolver {
    private volatile boolean acceptComputations = true;
    private final ExecutorService activeThreads = Executors.newCachedThreadPool(); // Główna pula wątków.

    @Override
    public CircuitValue solve(Circuit c) {
        // Od momentu przerwania, obiekty CircuitValue będące wynikiem nowych obliczeń mogą zwracać
        // InterruptedException, gdy wywołamy na nich getValue().
        if (!acceptComputations) {
            return new ParallelBrokenCircuitValue();
        }

        ParallelCircuitValue circuitValue = new ParallelCircuitValue(); // Wynik.

        // Tworzymy oddzielny początkowy wątek dla tego Circuit.
        activeThreads.submit(() -> {
            try {
                boolean result = recursiveSolve(c.getRoot());
                circuitValue.complete(result);
            } catch (InterruptedException e) {
                circuitValue.interrupt();
            }
        });

        return circuitValue;
    }

    @Override
    public void stop() {
        // Wywołanie metody stop() powinno spowodować zaprzestanie przyjmowania nowych zleceń solve()...
        acceptComputations = false;

        // ...oraz niezwłocznie zakończyć wszystkie obecnie trwające obliczenia tego solvera.
        activeThreads.shutdownNow();
    }

    // Główna funkcja dla obliczenia wartości.
    private boolean recursiveSolve(CircuitNode node) throws InterruptedException {
        // Najpierw sprawdzamy, czy przypadkiem nie jesteśmy przerwani lub nasz solver nie przyjmuje już obliczeń.
        if (Thread.currentThread().isInterrupted() || !acceptComputations) {
            throw new InterruptedException();
        }

        // Jeżeli to jest liść, możemy po prostu zwrócić wartość.
        if (node.getType() == NodeType.LEAF) {
            return ((LeafNode) node).getValue();
        }

        // Uruchomiamy potrzebne metody.
        CircuitNode[] args = node.getArgs();
        return switch (node.getType()) {
            case AND -> solveAND(args);
            case OR -> solveOR(args);
            case GT -> solveThreshold(args, ((ThresholdNode) node).getThreshold(), true);
            case LT -> solveThreshold(args, ((ThresholdNode) node).getThreshold(), false);
            case NOT -> solveNOT(args);
            case IF -> solveIF(args);
            default -> throw new RuntimeException();
        };
    }

    private boolean solveAND(CircuitNode[] args) throws InterruptedException {
        CountDownLatch latch = new CountDownLatch(args.length); // Będzie używana dla oczekiwania na result.
        AtomicBoolean result = new AtomicBoolean(true);

        // Pomocnicza pula dla obliczenia tego operatora.
        final ExecutorService threads = Executors.newCachedThreadPool();

        // Dla każdego wyrażenia uruchomiamy nowy wątek.
        for (CircuitNode arg : args) {
            threads.submit(() -> {
                try {
                    // Jeżeli chociaż jedno wyrażenie jest false, przerywamy inne obliczenia i result = false.
                    if (!recursiveSolve(arg)) {
                        result.set(false);

                        threads.shutdownNow();
                    }
                } catch (InterruptedException ignored) {
                    Thread.currentThread().interrupt();
                } finally {
                    latch.countDown();
                }
            });
        }

        // Jeżeli przy czekaniu na wynik ktoś przerwał główny wątek tego obliczenia, musimy przerwać też jego dzieci.
        try {
            latch.await();
        } catch (InterruptedException ignored) {
            threads.shutdownNow();

            throw new InterruptedException();
        }

        return result.get();
    }

    private boolean solveOR(CircuitNode[] args) throws InterruptedException {
        CountDownLatch latch = new CountDownLatch(args.length); // Będzie używana dla oczekiwania na result.
        AtomicBoolean result = new AtomicBoolean(false);

        final ExecutorService threads = Executors.newCachedThreadPool();

        // Dla każdego wyrażenia uruchomiamy nowy wątek.
        for (CircuitNode arg : args) {
            threads.submit(() -> {
                try {
                    // Jeżeli chociaż jedno wyrażenie jest true, przerywamy inne obliczenia oraz result = true.
                    if (recursiveSolve(arg)) {
                        result.set(true);

                        threads.shutdownNow();
                    }
                } catch (InterruptedException ignored) {
                    Thread.currentThread().interrupt();
                } finally {
                    latch.countDown();
                }
            });
        }

        // Jeżeli przy czekaniu na wynik ktoś przerwał główny wątek tego obliczenia, musimy przerwać też jego dzieci.
        try {
            latch.await();
        } catch (InterruptedException ignored) {
            threads.shutdownNow();

            throw new InterruptedException();
        }

        return result.get();
    }

    // Zjednoczona funkcja dla obliczenia GT oraz LT. Jeżeli greater jest true, obliczamy GT.
    private boolean solveThreshold(CircuitNode[] args, int threshold, boolean greater) throws InterruptedException {
        CountDownLatch latch = new CountDownLatch(args.length); // Będzie używana dla oczekiwania na result.
        AtomicInteger trueCount = new AtomicInteger(0);
        AtomicInteger falseCount = new AtomicInteger(0);

        final ExecutorService threads = Executors.newCachedThreadPool();

        // Dla każdego wyrażenia uruchomiamy nowy wątek.
        for (CircuitNode arg : args) {
            threads.submit(() -> {
                try {
                    // Aktualizujemy liczniki true i false.
                    if (recursiveSolve(arg)) {
                        trueCount.incrementAndGet();
                    } else {
                        falseCount.incrementAndGet();
                    }
                    int tTrue = trueCount.get();
                    int tFalse = falseCount.get();

                    // Jeżeli już spełniony warunek dla GT lub LT, kończymy obliczenia.
                    if ((greater && tTrue > threshold) || (!greater && args.length - tFalse < threshold)) {
                        threads.shutdownNow();
                    }

                    // Jeżeli warunek nie może być spełniony dla GT lub LT, kończymy obliczenia.
                    if ((greater && args.length - tFalse <= threshold) || (!greater && tTrue >= threshold)) {
                        threads.shutdownNow();
                    }
                } catch (InterruptedException ignored) {
                    Thread.currentThread().interrupt();
                } finally {
                    latch.countDown();
                }
            });
        }

        // Jeżeli przy czekaniu na wynik ktoś przerwał główny wątek tego obliczenia, musimy przerwać też jego dzieci.
        try {
            latch.await();
        } catch (InterruptedException ignored) {
            threads.shutdownNow();

            throw new InterruptedException();
        }

        return greater ? trueCount.get() > threshold : trueCount.get() < threshold;
    }

    private boolean solveNOT(CircuitNode[] args) throws InterruptedException {
        return !recursiveSolve(args[0]);
    }

    private boolean solveIF(CircuitNode[] args) throws InterruptedException {
        AtomicBoolean[] results = new AtomicBoolean[args.length]; // Wyniki obliczeń wyrażeń args.
        AtomicBoolean[] computed = new AtomicBoolean[args.length]; // Sprawdzanie, czy wynik args jest obliczony.

        // Inicjalizujemy tablicy.
        for (int i = 0; i < results.length; ++i) {
            results[i] = new AtomicBoolean(false);
            computed[i] = new AtomicBoolean(false);
        }

        // Zmienna dla wyjaśnienia, czy musimy przerwać obliczenie condition.
        AtomicBoolean interruptCondition = new AtomicBoolean(false);

        CountDownLatch latch = new CountDownLatch(args.length);
        List<Thread> threads = new ArrayList<>();

        // Wątek obsługujący args[1].
        threads.add(new Thread(() -> {
            try {
                results[1].set(recursiveSolve(args[1]));
                computed[1].set(true);

                // Jeżeli mamy obliczoną args[2] ORAZ wartości args[1] i args[2] są równe,
                // nie musimy obliczać condition, bo wszystko jedno, co wybierzemy.
                if (computed[2].get() && results[1].get() == results[2].get()) {
                    interruptCondition.set(true);
                    latch.countDown(); // Robimy dodatkowy countDown, żeby główny wątek przeszedł dalej.
                }
            } catch (InterruptedException ignored) {
                Thread.currentThread().interrupt();
            } finally {
                latch.countDown();
            }
        }));

        // Wątek obsługujący args[2].
        threads.add(new Thread(() -> {
            try {
                results[2].set(recursiveSolve(args[2]));
                computed[2].set(true);

                // Jeżeli mamy obliczoną args[1] ORAZ wartości args[1] i args[2] są równe,
                // nie musimy obliczać condition, bo wszystko jedno, co wybierzemy.
                if (computed[1].get() && results[1].get() == results[2].get()) {
                    interruptCondition.set(true);
                    latch.countDown(); // Robimy dodatkowy countDown, żeby główny wątek przeszedł dalej.
                }
            } catch (InterruptedException ignored) {
                Thread.currentThread().interrupt();
            } finally {
                latch.countDown();
            }
        }));

        // Wątek obsługujący condition.
        threads.add(new Thread(() -> {
            try {
                results[0].set(recursiveSolve(args[0]));
                computed[0].set(true);

                // Jeżeli condition jest true, nie musimy już obliczać args[2].
                if (results[0].get()) {
                    threads.get(1).interrupt();
                } else { // Jeżeli condition jest false, nie musimy już obliczać args[1].
                    threads.get(0).interrupt();
                }
            } catch (InterruptedException ignored) {
                Thread.currentThread().interrupt();
            } finally {
                latch.countDown();
            }
        }));

        for (Thread thread : threads) {
            thread.start();
        }

        // Jeżeli przy czekaniu na wynik ktoś przerwał główny wątek tego obliczenia, musimy przerwać też jego dzieci.
        try {
            latch.await();
        } catch (InterruptedException ignored) {
            // Przerywamy wszystkie wątki.
            for (Thread thread : threads) {
                thread.interrupt();
            }

            throw new InterruptedException();
        }

        // Musimy też przerwać obliczenie condition w przypadku, gdy wartości args[1] i args[2] są równe.
        if (interruptCondition.get()) {
            threads.get(2).interrupt();
        }

        return results[0].get() ? results[1].get() : results[2].get();
    }
}
