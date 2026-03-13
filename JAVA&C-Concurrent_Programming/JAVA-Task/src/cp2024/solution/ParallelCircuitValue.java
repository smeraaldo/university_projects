package cp2024.solution;

import cp2024.circuit.CircuitValue;
import java.util.concurrent.CountDownLatch;

public class ParallelCircuitValue implements CircuitValue {
    private final CountDownLatch latch = new CountDownLatch(1); // Zasuwka dla czekania getValue().
    private volatile boolean value;
    private volatile boolean interrupted = false;

    @Override
    public boolean getValue() throws InterruptedException {
        // Czekamy, aż wartość będzie wyliczona.
        latch.await();

        // Od momentu przerwania, obiekty CircuitValue będące wynikiem przerwanych obliczeń mogą zwracać
        // InterruptedException, gdy wywołamy na nich getValue().
        if (interrupted) {
            throw new InterruptedException();
        }

        return value;
    }

    // Ustawiamy value oraz opuszczamy zasuwkę.
    public void complete(boolean value) {
        this.value = value;

        latch.countDown();
    }

    // Robimy interrupt.
    public void interrupt() {
        this.interrupted = true;

        latch.countDown();
    }
}

