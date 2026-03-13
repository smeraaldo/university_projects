package main;

import elementy.Akcja;
import inwestorzy.Inwestor;
import inwestorzy.InwestorRANDOM;
import inwestorzy.InwestorSMA;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Scanner;
import java.util.regex.PatternSyntaxException;

public class Symulacja {
    private final List<Inwestor> inwestorzy;
    private final List<Akcja> akcji;
    private final LinkedHashMap<Akcja, Integer> portfel;
    private int gotówka;

    private final String nazwaPliku;
    private final int liczbaTur;

    public Symulacja(String[] args) {
        // Sprawdzamy liczbę argumentów.
        if (args.length != 2) {
            System.out.println("[ERROR] Użycie: java GPWSimulation <input file> <number>");
            System.exit(1);
        }

        // Inicjalizujemy inwestorów, akcji i portfel.
        inwestorzy = new ArrayList<>();
        akcji = new ArrayList<>();
        portfel = new LinkedHashMap<>();

        // Czytamy plik wejściowy.
        this.nazwaPliku = args[0];
        try {
            odczytajPlik();
        } catch (IOException e) {
            System.out.println("[ERROR] File " + nazwaPliku + " not found.");
            System.exit(1);
        }

        // Sprawdzamy liczbę tur.
        int liczbaTur = 0;
        try {   // Sprawdzamy liczbę tur (musi być int).
            liczbaTur = Integer.parseInt(args[1]);
        } catch (NumberFormatException e) {
            System.out.println("[ERROR] Drugi argument musi być typu int.");
            System.exit(1);
        }

        this.liczbaTur = liczbaTur;
    }

    private void odczytajPlik() throws IOException {
        // Licznik numera linii bez #.
        int licznik = 0;

        String liniaZInwestorami = null;
        Scanner sc = new Scanner(new File(nazwaPliku), StandardCharsets.UTF_8);

        while (sc.hasNextLine()) {
            String line = sc.nextLine();

            // Wiersze rozpoczynające się od znaku # powinny zostać zignorowane przez parser.
            if (!(line.startsWith("#"))) {
                ++licznik;
                switch (licznik) {
                    case 1 -> liniaZInwestorami = line;
                    case 2 -> odczytajAkcji(line);
                    case 3 -> odczytajPortfel(line);
                    default -> {
                        System.out.println("[ERROR] Za dużo linijek. Powinno być tylko 3.");
                        System.exit(1);
                    }
                }
            }
        }

        // Sprawdzamy jeszcze liczbę linijek.
        if (licznik < 3) {
            System.out.println("[ERROR] Za mało linijek. Powinno być chociaż 3.");
            System.exit(1);
        }

        sc.close();

        // Teraz trzeba odczytać inwestorów, żeby ustawić ich portfeli.
        odczytajInwestorów(liniaZInwestorami);
    }

    private void odczytajInwestorów(String line) {
        Scanner sc  = new Scanner(line);

        // Czytamy wszystkich inwestorów.
        while (sc.hasNext()) {
            String word = sc.next();

            if (word.equals("R")) {
                inwestorzy.add(new InwestorRANDOM(gotówka, portfel));
            } else if (word.equals("S")) {
                inwestorzy.add(new InwestorSMA(gotówka, portfel));
            } else {
                System.out.println("[ERROR] Błędny typ inwestora! Są tylko 2 typy inwestorów: R i S.");
                System.exit(1);
            }
        }

        sc.close();
    }

    private void odczytajAkcji(String line) {
        Scanner sc  = new Scanner(line);

        while (sc.hasNext()) {
            String word = sc.next();

            String[] parts = null;
            // Dzielimy słowo na dwie części.
            try {   // Sprawdzamy, czy wszystko poszło dobra.
                parts = word.split(":");
            }
            catch (PatternSyntaxException e) {
                System.out.println("[ERROR] Akcja musi być podana jako AKCJA:OstatniaCena. ");
                System.exit(1);
            }

            if (parts.length != 2 || parts[0].length() > 5) {
                System.out.println("[ERROR] Akcja musi być podana jako AKCJA:OstatniaCena i zawierać <6 znaków. ");
                System.exit(1);
            }

            // Obsłużmy ostatnią cenę.
            int part2 = 0;
            try {   // Sprawdzamy ostatnią cenę (musi być int).
                part2 = Integer.parseInt(parts[1]);
            }
            catch (NumberFormatException e) {
                System.out.println("[ERROR] Liczba akcji musi być typu int.");
                System.exit(1);
            }

            if (part2 < 0) {
                System.out.println("[ERROR] Liczba akcji musi być nieujemna.");
                System.exit(1);
            }

            akcji.add(new Akcja(parts[0], part2));
        }
    }

    private void odczytajPortfel(String line) {
        Scanner sc  = new Scanner(line);
        int licznik = 0;

        while (sc.hasNext()) {
            ++licznik;
            String word = sc.next();

            // Obsłużmy gotówkę.
            if (licznik == 1) {
                try {   // Sprawdzamy gotówkę (musi być int).
                    gotówka = Integer.parseInt(word);
                }
                catch (NumberFormatException e) {
                    System.out.println("[ERROR] Liczba gotówki musi być typu int.");
                    System.exit(1);
                }

                if (gotówka < 0) {
                    System.out.println("[ERROR] Liczba gotówki musi być nieujemna.");
                    System.exit(1);
                }
            } else {
                // Obsłużmy portfel akcji.
                // Dzielimy słowo na dwie części.
                String[] parts = null;
                try {   // Sprawdzamy, czy wszystko poszło dobra.
                    parts = word.split(":");
                }
                catch (PatternSyntaxException e) {
                    System.out.println("[ERROR] Portfel musi być podany jako AKCJA:LiczbaAkcji.");
                    System.exit(1);
                }

                if (parts.length != 2) {
                    System.out.println("[ERROR] Portfel musi być podany jako AKCJA:LiczbaAkcji.");
                    System.exit(1);
                }

                // Teraz szukamy akcję.
                Akcja akcja = null;
                for (Akcja a : akcji) {
                    if (a.toString().equals(parts[0])) {
                        akcja = a;
                        break;
                    }
                }

                // Jeżeli nie znalazł akcji, kończymy program.
                if (akcja == null) {
                    System.out.println("[ERROR] Akcji " + parts[0] + " nie istnieje!");
                    System.exit(1);
                }

                // Teraz sprawdzamy liczbę akcji.
                int part2 = 0;
                try {   // Sprawdzamy liczbę akcji (musi być int).
                    part2 = Integer.parseInt(parts[1]);

                    if (part2 < 0) {
                        System.out.println("[ERROR] Liczba akcji musi być nieujemna.");
                        System.exit(1);
                    }
                }
                catch (NumberFormatException e) {
                    System.out.println("[ERROR] Liczba akcji musi być typu int.");
                    System.exit(1);
                }



                portfel.put(akcja, part2);
            }
        }

        // Portfel zawierać gotówkę oraz chociaż jedną akcję.
        if (licznik < 2) {
            System.out.println("[ERROR] Portfel zawierać gotówkę oraz chociaż jedną akcję.");
            System.exit(1);
        }

        // Musimy jeszcze sprawdzić, czy portfel zawiera akcje, które są w obrocie.
        for (Akcja akc : akcji) {
            if (!portfel.containsKey(akc)) {
                System.out.println("[ERROR] Portfel musi zawierać akcji, które są w obrocie.");
                System.exit(1);
            }
        }

        sc.close();
    }

    public void uruchom() {
        // Uruchomiamy system transakcyjny.
        SystemTransakcyjny systemTransakcyjny = new SystemTransakcyjny(inwestorzy, akcji, liczbaTur);
        systemTransakcyjny.uruchom();
    }
}
