package Main;

import Elementy.LiniaTramwajowa;
import Elementy.Przystanek;

import java.util.Arrays;
import java.util.Objects;
import java.util.Scanner;

import static Elementy.Pojazdy.Tramwaj.getLiczbęMiejśćWTramwaju;
import static Elementy.Przystanek.getPojemnośćPrzystanków;
import static Elementy.Przystanek.setPojemnośćPrzystanków;
import static Elementy.Pojazdy.Tramwaj.setLiczbęMiejśćWTramwaju;

public class Symulacja {
    private final int liczbaDni;
    private final int liczbaLinii;
    private final int liczbaPasażerów;
    private final int liczbaPrzystanków;

    private final Przystanek[] przystanki;
    private final LiniaTramwajowa[] linieTramwajowe;

    private int aktualnyDzień;

    // Zmienne dla statystyki.
    private static int[] łączneLiczbyPrzejazdów;
    private static int[] łączneLiczbyCzekania;

    public Symulacja() {
        Scanner sc = new Scanner(System.in);

        // Czytamy liczbę dni symulacji, pojemność i liczbę przystanków.
        this.liczbaDni = sc.nextInt();
        setPojemnośćPrzystanków(sc.nextInt());
        liczbaPrzystanków = sc.nextInt();
        this.przystanki = new Przystanek[liczbaPrzystanków];

        // Czytamy przystanki.
        for (int i = 0; i < przystanki.length; ++i)
            this.przystanki[i] = new Przystanek(sc.next());

        this.liczbaPasażerów = sc.nextInt();

        setLiczbęMiejśćWTramwaju(sc.nextInt());
        this.liczbaLinii = sc.nextInt();
        this.linieTramwajowe = new LiniaTramwajowa[liczbaLinii];

        // Robimy linie tramwajowe z numerem i, liczbą tramwajów sc.nextInt() i długością trasy sc.nextInt().
        for (int i = 0; i < liczbaLinii; ++i) {
            LiniaTramwajowa lt = new LiniaTramwajowa(i, sc.nextInt(), sc.nextInt());

            // Czytamy wszystkie przystanki i czas dojazdu do nie.
            for (int j = 0; j < lt.getPrzystanki().length; ++j) {
                lt.setPrzystanek(znajdźPrzystanek(sc.next()), j);
                lt.setCzasDojazdu(sc.nextInt(), j);
            }

            this.linieTramwajowe[i] = lt;
        }

        this.aktualnyDzień = 0;
        Symulacja.łączneLiczbyPrzejazdów = new int[liczbaDni];
        Symulacja.łączneLiczbyCzekania = new int[liczbaDni];
    }

    public int getLiczbaPasażerów() {
        return liczbaPasażerów;
    }

    public LiniaTramwajowa[] getLinieTramwajowe() {
        return linieTramwajowe;
    }

    public int getAktualnyDzień() {
        return aktualnyDzień;
    }

    public Przystanek[] getPrzystanki() {
        return przystanki;
    }

    public int getLiczbaLinii() {
        return liczbaLinii;
    }

    // Szuka przystanek po nazwie.
    public Przystanek znajdźPrzystanek(String nazwa) {
        for (Przystanek przystanek : przystanki) {
            if (Objects.equals(przystanek.toString(), nazwa))
                return przystanek;
        }

        // Gdy nazwa jest błędna, kończymy program.
        System.out.println("Przystanku o nazwie" + nazwa + "nie istnieje!");
        System.exit(0);
        return null;
    }

    public static void zwiększŁączneLiczbyPrzejazdów(int dzień) {
        ++Symulacja.łączneLiczbyPrzejazdów[dzień];
    }

    public static void zwiększŁącznąLiczbęCzekania(int dzień, int ile) {
        Symulacja.łączneLiczbyCzekania[dzień] += ile;
    }

    public void wyświetlWczytaneParametry() {
        System.out.println("********** Parametry Symulacji **********");

        System.out.println("* Liczba dni symulacji: " + liczbaDni);
        System.out.println("* Pojemność przystanku: " + getPojemnośćPrzystanków());
        System.out.println("* Liczba przystanków: " + liczbaPrzystanków);

        System.out.println("* Nazwy przystanków: ");
        for (Przystanek przystanek : przystanki) {
            System.out.println("    " + przystanek);
        }

        System.out.println("* Liczba pasażerów: " + liczbaPasażerów);
        System.out.println("* Pojemność tramwaju: " + getLiczbęMiejśćWTramwaju());
        System.out.println("* Liczba linii: " + liczbaLinii);

        // Idziemy po wszystkich liniach tramwajowych i wypisujemy je przystanki.
        for (LiniaTramwajowa lt : linieTramwajowe) {
            System.out.println("* Przystanki i czas dojazdu do nich linii nr. " + lt.getNumer() + ":");
            Przystanek[] przystankiLT = lt.getPrzystanki();

            for (int i = 0; i < przystankiLT.length; ++i) {
                System.out.println("    " + przystankiLT[i] + ", czas dojazdu: " + lt.getCzasDojazdu(i));
            }
        }
    }

    public void wyświetlStatystykęDnia(int dzień) {
        System.out.println("* Statystyka dnia nr. " + dzień + ":");
        System.out.println("    Łączna liczba przejazdów: " + łączneLiczbyPrzejazdów[dzień]);
        System.out.println("    Łączny czas czekania na przystankach: " + łączneLiczbyCzekania[dzień]);
    }

    public void uruchomSymulację() {
        wyświetlWczytaneParametry();

        System.out.println("********** Zdarzenia **********");
        // Musimy sprawdzić, czy będą zdarzenia w tej symulacji.
        int liczbaTramwajów = 0;
        for (LiniaTramwajowa lt : linieTramwajowe) {
            liczbaTramwajów += lt.getLiczbaTramwajów();
        }

        // Jeżeli liczba dni będzie 0 lub nie będzie pasażerów i tramwajów, nie będzie też zdarzeń.
        if (liczbaDni == 0 || (liczbaPasażerów == 0 && liczbaTramwajów == 0)) {
            System.out.println("* Nie ma zdarzeń :(");
        }

        // Dla każdego dnia uruchomiamy nową kolejkę.
        while (aktualnyDzień < liczbaDni) {
            Kolejka kolejka = new Kolejka(this);
            kolejka.wypełnijKolejkę();
            kolejka.uruchomKolejkę();

            ++aktualnyDzień;
        }

        System.out.println("********** Statystyka symulacji **********");

        // Wyświetlamy statystykę każdego dnia.
        for (int i = 0; i < liczbaDni; ++i)
            wyświetlStatystykęDnia(i);

        // Wyświetlamy statystykę całej symulacji.
        System.out.println("* Statystyka całej symulacji: ");

        double lPrzejazdów = Arrays.stream(łączneLiczbyPrzejazdów).sum();
        System.out.println("    Łączna liczba przejazdów pasażerów: " + lPrzejazdów);

        // Jeżeli lPrzejazdów = 0, żeby nie było dzielenia przez 0, po prostu czasCzek = 0.0.
        double czasCzek = lPrzejazdów == 0 ? 0.0 : (double) Arrays.stream(łączneLiczbyCzekania).sum() / lPrzejazdów;
        System.out.println("    Średni czas czekania na przystanku: " + czasCzek);
    }
}
