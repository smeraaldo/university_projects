package Zdarzenia;

import Elementy.Pasażer;
import Elementy.Przystanek;

import static Main.Losowanie.losuj;

/* Klasa obsługuje zdarzenia wychodzenia pasażerów do przystanków. */

public class ZdarzeniePasażerowe extends Zdarzenie {
    private final Pasażer pasażer;
    private final Przystanek przystanek;

    public ZdarzeniePasażerowe(int dzień, Pasażer pasażer, Przystanek przystanek) {
        // Czas dla zdarzenia jest dowolny z 6:00 (360) do 12:00 (720).
        super(dzień, losuj(360, 720));

        this.przystanek = przystanek;
        this.pasażer = pasażer;
    }

    // Musimy przekazać, że na Przystanku jest jakiś Pasażer (tylko w tym przypadku, gdy przystanek nie jest pełny).
    @Override
    public void obsłużZdarzenie() {
        String czasIDzień = konwertujDzień() + konwertujCzas() + ":";
        int nr = pasażer.getNumer();

        if (!(przystanek.czyPełny())) {
            przystanek.setPasażer(pasażer);
            System.out.println(czasIDzień + " Pasażer " + nr + " przyszedł na przystanek " + przystanek + ".");

            // Ustawiamy czas, kiedy pasażer został dodany do przystanku, dla pasażera.
            pasażer.setCzas(getCzas());
        } else {
            String wróci = " wróci do domu, bo przystanek ";
            System.out.println(czasIDzień + " Pasażer " + nr + wróci + przystanek + "jest pełny.");
        }
    }
}
