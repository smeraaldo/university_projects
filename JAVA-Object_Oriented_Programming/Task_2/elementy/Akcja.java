package elementy;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;

public class Akcja {
    private final String identyfikator;
    private int ostatniaCena;

    private final LinkedHashMap<Integer, Integer> ostatnieCeny;
    // Tutaj są przechowywane dane w postaci numer tury, SMA 10 > SMA 5.
    private final List<Boolean> sma;

    public Akcja(String identyfikator, int ostatniaCena) {
        this.identyfikator = identyfikator;
        this.ostatniaCena = ostatniaCena;

        ostatnieCeny = new LinkedHashMap<>();
        sma = new ArrayList<>();
    }

    public Boolean jakieByłoPrzecięcie() {
        // Nie ma danych.
        if (sma.size() < 2) {
            return null;
        }

        boolean akt = sma.getLast();
        sma.removeLast();
        boolean poprzedni = sma.getLast();
        sma.add(akt);

        if (akt && !poprzedni) { // Przecięcie od dołu, więc kupno, czyli true.
            return true;
        } else if (!akt && poprzedni) { // Przecięcie z góry, więc sprzedaż, czyli false.
            return false;
        }
        return null;
    }

    public int getOstatniaCena() {
        return ostatniaCena;
    }

    public void setOstatniaCena(int ostatniaCena, int nrAktTury) {
        this.ostatniaCena = ostatniaCena;

        // Dodajemy ostatnią cenę do mapy.
        ostatnieCeny.put(nrAktTury, ostatniaCena);
        // Aktualizujemy SMA.
        sma.add(porównujSMA(nrAktTury));
    }

    public boolean porównujSMA(int nrAktTury) {
        // Obliczmy SMA 5.
        int suma5 = 0;
        int licznik1 = 0;

        // Idziemy, póki nie dojdziemy do 5 ostatnich cen, a potem obliczmy ich średnią.
        for (Integer nrTury : ostatnieCeny.keySet()) {
            if (nrTury > nrAktTury - 5) {
                suma5 += ostatnieCeny.get(nrTury);
                ++licznik1;
            }
        }

        // Obliczamy SMA 10
        int suma10 = 0;
        int licznik2 = 0;

        // Idziemy, póki nie dojdziemy do 10 ostatnich cen, a potem obliczmy ich średnią.
        for (Integer nrTury : ostatnieCeny.keySet()) {
            if (nrTury > nrAktTury - 10) {
                suma10 += ostatnieCeny.get(nrTury);
                ++licznik2;
            }
        }

        return suma10 / licznik2 > suma5 / licznik1;
    }

    @Override
    public String toString() {
        return identyfikator;
    }
}
