package Elementy;

import Elementy.Pojazdy.Tramwaj;

import java.util.Arrays;

public class LiniaTramwajowa {
    private final int numer;
    private final Przystanek[] przystanki;
    private final int liczbaTramwajów;
    private final int[] czasDojazdu;

    private Tramwaj[] tramwaje;
    private int wypełnionośćTramwaje;

    public LiniaTramwajowa(int numer, int liczbaTramwajów, int liczbaPrzystanków) {
        this.numer = numer;
        this.liczbaTramwajów = liczbaTramwajów;

        tramwaje = new Tramwaj[liczbaTramwajów];
        przystanki = new Przystanek[liczbaPrzystanków];
        czasDojazdu = new int[liczbaPrzystanków];
    }

    public Przystanek[] getPrzystanki() {
        return przystanki;
    }

    public int getLiczbaTramwajów() {
        return liczbaTramwajów;
    }

    public int getNumer() {
        return numer;
    }

    public int getCzasDojazdu(int i) {
        return czasDojazdu[i];
    }

    public void setPrzystanek(Przystanek przystanek, int i) {
        przystanki[i] = przystanek;
    }

    public void setCzasDojazdu(int czas, int i) {
        czasDojazdu[i] = czas;
    }

    public void dodajTramwaj(Tramwaj tramwaj) {
        tramwaje[wypełnionośćTramwaje] = tramwaj;
        ++wypełnionośćTramwaje;
    }

    public void wyczyśćTramwaje() {
        // Musimy wyczyść pasażerów dla wszystkich tramwajów tej linii.
        for (Tramwaj tramwaj : tramwaje) {
            if (!tramwaj.czyPusty())
                tramwaj.wyczyśćPasażerów();
        }

        // Musimy jeszcze wyczyść same tramwaje.
        tramwaje = new Tramwaj[liczbaTramwajów];
        wypełnionośćTramwaje = 0;
    }

    // Metoda dla obliczenia czasu przejazdu trasy w jedną stronę z postojem na pętli.
    public int obliczCzasNaTrasie() {
        return Arrays.stream(czasDojazdu).sum() ;
    }
}
