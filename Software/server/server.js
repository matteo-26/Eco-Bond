import express from 'express';
import cors from 'cors';

const app = express();

app.use(cors());
app.use(express.json());
const PORT = 5000;

//simulazione DB 
let datiAttuali = {
  litri: 0,
  portata: 0,
  ultimoAggiornamento: new Date()
}


//ricevimento dati da ESP32
app.post('/api/consumo', (req, res) => {

  console.log("Dati ricevuti dall'ESP32:", req.body);

  const {litri, portata} = req.body;

  datiAttuali = {
    litri: litri,
    portata: portata,
    ultimoAggiornamento: new Date()
  }

  console.log(`RICEVUTO DALL'ESP32 -> Litri consumati: ${litri} m³, Litri istantanei ${portata} L/min`);

  // Rispondiamo all'ESP32 che è andato tutto bene
  res.status(200).send({ message: "Dati ricevuti!" });
});


//Invio dati dashboard
app.get('/api/dati', (req, res) => {
  console.log("Dati inviati alla dashboard:", datiAttuali);

  res.status(200).json(datiAttuali);
})

app.listen(PORT, '0.0.0.0', () => {
  console.log(`Server is running on port ${PORT}`);
});

