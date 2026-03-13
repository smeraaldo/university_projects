package Zdarzenia;

public abstract class Zdarzenie {
    private final int dzień;    // Numer dnia.
    private final int czas;    // Aktualny czas dnia w minutach.

    public Zdarzenie(int dzień, int czas) {
        this.dzień = dzień;
        this.czas = czas;
    }

    public int getCzas() {
        return czas;
    }

    public int getDzień() {
        return dzień;
    }

    // Konwertuje dzień w String.
    public String konwertujDzień() {
        return dzień + ", ";
    }

    // Konwertuje czas w String.
    public String konwertujCzas() {
        String godzina;
        if (czas / 60 < 10) { // Jeżeli godzina < 10, musimy dodać 0, żeby było 09:XX, a nie 9:XX.
            godzina = "0" + czas / 60;
        } else {
            godzina = String.valueOf(czas / 60);
        }

        String minuty;
        if (czas % 60 < 10) { // Jeżeli czas < 10, musimy dodać 0, żeby było XX:06, a nie XX:6.
            minuty = "0" + czas % 60;
        } else {
            minuty = String.valueOf(czas % 60);
        }

        return godzina + ":" + minuty;
    }

    public abstract void obsłużZdarzenie();
}
