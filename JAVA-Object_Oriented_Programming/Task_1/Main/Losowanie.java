package Main;

import java.util.Random;

public class Losowanie {
    // Zwykła metoda dla losowania z przedziału [dolna, górna];
    public static int losuj(int dolna, int górna) {
        Random random = new Random();
        return random.nextInt(górna - dolna + 1) + dolna;
    }
}
