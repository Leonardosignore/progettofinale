import java.io.IOException;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Set;
import java.util.TreeMap;

public class CreaGrafo {

    //constante per i lavori che voglio  selezionare da name.basics.tsv
    private static final Set<String> ACTOR_JOBS = Set.of("actor", "actress");

    // Metodo per verificare se almeno uno dei lavori è un attore o attrice
    /**
     * Controlla se almeno uno dei lavori è un attore o attrice.
     * @param jobs Array di lavori da controllare.
     * @return true se almeno uno dei lavori è un attore o attrice, false altrimenti.
     */
    private static boolean jobCheck (String [] jobs){
        for (String job : jobs) {
            if (ACTOR_JOBS.contains(job)) {
                return true;
            }
        }
        return false;
    }

    // Metodo per esportare gli attori in un file di testo
    /**
     * Esporta gli attori in un file di testo.
     * @param mappaOrdinata Mappa ordinata per codice degli attori da esportare.
     */
    private static void esportaAttoriInTxt (TreeMap<Integer, Attore> mappaOrdinata) {
            String path = "nomi.txt";
            try (FileWriter fw = new FileWriter(new File(path))){
                for (Integer key : mappaOrdinata.keySet()) {
                    Attore attore = mappaOrdinata.get(key);
                    fw.write(attore.getId() + "\t" + attore.getNome() + "\t" + attore.getAnnoNascita() + "\n");
                }
            } catch (IOException e) {
                System.err.println("Error writing file: " + e.getMessage());
            }
    }

    /**
     * Esporta il grafo in un file di testo.
     * @param sortedMap Mappa ordinata degli attori con i loro coprotagonisti.
     */
    private static void esportaGrafoInTxt (TreeMap<Integer, Attore> sortedMap ){
        File fileGrafo = new File("grafo.txt");
        try (FileWriter fw = new FileWriter(fileGrafo)) { // Apri il file una sola volta
            for (Integer actorID : sortedMap.keySet()) {
                fw.write(actorID.toString() + "\t" + sortedMap.get(actorID).getCoprotagonisti().size()); // Scrivi l'ID dell'attore
                Set<Integer> coprotagonisti = new java.util.TreeSet<>(sortedMap.get(actorID).getCoprotagonisti());
                for (Integer cop : coprotagonisti) {
                    fw.write("\t" + cop); // Scrivi i coprotagonisti separati da tab
                }
                fw.write("\n"); // Vai a capo dopo ogni attore
            }
        } catch (IOException e) {
            System.err.println("Error writing to file: " + e.getMessage());
            }
    }

    /**
     * Analizza il file titlePrincipals.tsv e crea una mappa che associa i titoli agli attori.
     * Popola anche il campo coprotagonisti degli attori nella collezione attori.
     * @param titlePrincipalsFile Il percorso del file titlePrincipals.tsv.
     * @param attori La mappa degli attori da popolare con i coprotagonisti.
     * @return Una mappa che associa i titoli agli attori.
     */
    private static HashMap<Integer, Set<Integer>> parseTitlePrincipals(String titlePrincipalsFile,HashMap<Integer, Attore> attori) {
    
        if (attori.isEmpty()) {
            System.err.println("Errore non ci sono attori");
            return new HashMap<>(); // Restituisce una mappa vuota se non ci sono attori
        }

        HashMap<Integer, Set<Integer>> cast = new HashMap<>();

        File file = new File(titlePrincipalsFile);
        try (BufferedReader reader = new BufferedReader(new FileReader(file))) {
            String line = reader.readLine(); // skip header

            while ((line = reader.readLine())!=null) {
                String[] parts = line.split("\t");

                if (parts.length < 3) {
                    System.err.println("Skipping malformed line: " + line);
                    continue; // Skip se la riga non ha abbastanza colonne
                }

                parts[0] = parts[0].substring(2); // Rimuove il prefisso "tt" dal titolo
                parts[2] = parts[2].substring(2); // Rimuove il prefisso "nm" dall'attore
                Integer titleID = Integer.parseInt(parts[0]);
                Integer actorID = Integer.parseInt(parts[2]);
                
                //controllo che faccia parte della collezione di attori
                if (attori.get(actorID) == null) continue;

                if (cast.containsKey(titleID)){
                    // Se il titolo esiste già, aggiungi l'attore al set
                    Set<Integer> attoriCast = cast.get(titleID);
                    attoriCast.add(actorID);
                } else {
                    // Altrimenti, crea un nuovo set e aggiungi l'attore
                    Set<Integer> attoriCast = new HashSet<>();
                    attoriCast.add(actorID);
                    cast.put(titleID, attoriCast);
                }
            }
        } catch (IOException e) {
            System.err.println("Error reading file: " + e.getMessage());
        }

        //popolo il campo coprotagonisti degli attori nella collezioni attori
        for (Integer film : cast.keySet()){ //per ogni film in cast 
            Set<Integer> filmCast = cast.get(film);
                for (Integer actorID : filmCast){ //per tutti gli attori
                Attore actor = attori.get(actorID); //prendo la struttura dati dell'attore
                //Set<Integer> coprotagonisti = actor.getCoprotagonisti(); //prendo l'insieme coprotagonisti
                actor.getCoprotagonisti().addAll(filmCast); //aggiungo tutti gli attori compreso lo stesso attore ai coprotagonisti
                actor.getCoprotagonisti().remove(actorID); //elimino me stesso perchè non collaboro con me stesso
            }
        }
        
        return cast; // restituisce una mappa con i titoli e gli attori
    }

    public static HashMap<Integer, Attore> parseNameBasic(String nameBasicsFile) {

        File file = new File(nameBasicsFile);
        HashMap<Integer, Attore> attori = new HashMap<>();

        if (!file.exists()) {
            System.err.println("Error: File 'name.basics.tsv' not found.");
            return attori; // Restituisce una mappa vuota
        }
        
        try (BufferedReader reader = new BufferedReader(new FileReader(file))){
            String line = reader.readLine(); // Skip header

            while ((line = reader.readLine()) != null){

                String[] parts = line.split("\t");
                if (parts.length < 5) {
                    System.err.println("Skipping malformed line: " + line);
                    continue;
                }

                String [] jobs = parts[4].split(",");

                if (!jobCheck(jobs) || parts[2].equals("\\N")) {
                    continue; // Skip se non è un attore o attrice
                }

                parts[0] = parts[0].substring(2);
                attori.put(Integer.parseInt(parts[0]), new Attore(Integer.parseInt(parts[0]), parts[1], Integer.parseInt(parts[2])));
            }
        } catch (IOException e) {
            System.err.println("Error reading file: " + e.getMessage());
        }
        return attori;
    }

    // Metodo principale per eseguire il programma
    /**
     * Metodo principale per eseguire il programma.
     * @param args Argomenti della riga di comando: il primo è il file nameBasics.tsv e il secondo è il file titlePrincipals.tsv.
     */
    public static void main (String[] args) {

        if (args.length < 2) {
            System.err.println("Usa: java CreaGrafo <nameBasicsFile> <titlePrincipalsFile>");
            return;
        }


        String nameBasicsFile = args[0];
        String titlePrincipalsFile = args[1];

        //System.out.println("Inizio parsing nameBasics...");
        HashMap<Integer, Attore> attori = parseNameBasic(nameBasicsFile);

        //ordino gli attori per id
        TreeMap<Integer, Attore> attoriOrdinati = new TreeMap<>(attori);

        //System.out.println("Attori caricati: " + attori.size());
        esportaAttoriInTxt(attoriOrdinati);
        //System.out.println("Attori esportati in nomi.txt");

        //System.out.println("Inizio parsing titlePrincipals...");
        CreaGrafo.parseTitlePrincipals(titlePrincipalsFile,attori);
        //System.out.println("Parsing titlePrincipals completato.");

        //System.out.println("Inizio esportazione grafo in grafo.txt...");
        esportaGrafoInTxt(attoriOrdinati);
        //System.out.println("Grafo esportato in grafo.txt");
        //System.out.println("Tempo totale: " + minuti +" minuti e " + (totSecondi - (minuti*60)) +" secondi");

    }
}