package Elementy;

public class Pojazd {
    private final int numer;
    private final LiniaTramwajowa liniaTramwajowa;

    public Pojazd(int numer, LiniaTramwajowa linia) {
        this.numer = numer;
        this.liniaTramwajowa = linia;
    }

    public LiniaTramwajowa getLiniaTramwajowa() {
        return liniaTramwajowa;
    }

    public int getNumer() {
        return numer;
    }
}
