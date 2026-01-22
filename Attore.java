import java.util.HashSet;
import java.util.Set;

public class Attore {
    int codice; // codice identificativo dell'attore
    String nome; // nome (e cognome) dell'attore
    int anno; //anno di nascita
    Set<Integer> coprotagonisti; // insieme di codici degli attori con cui ha recitato

    public Attore(int codice, String nome, int anno) {
        this.codice = codice;
        this.nome = nome;
        this.anno = anno;
        this.coprotagonisti = new HashSet<>();
    }
    
    public String toString() {
        return "Attore{" +
                "codice=" + codice +
                ", nome='" + nome + '\'' +
                ", anno=" + anno +
                ", coprotagonisti=" + coprotagonisti +
                '}';
    }

    public int getId() {
        return this.codice;
    }

    public String getNome() {
        return this.nome;
    }

    public int getAnnoNascita() {
        return this.anno;
    }

    public Set<Integer> getCoprotagonisti() {
        return this.coprotagonisti;
    }
}