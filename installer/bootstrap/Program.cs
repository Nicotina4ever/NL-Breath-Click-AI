// ============================================================================
//  Program.cs — Avvio dell'installer di BreathClick AI Reducer
//
//  Questo eseguibile contiene al proprio interno il pacchetto completo
//  (circa 27 MB) come risorsa. All'avvio lo estrae in una cartella temporanea,
//  esegue install.ps1 e ripulisce.
//
//  Perche' un bootstrap e non un vero motore di installazione: cosi' la logica
//  di installazione resta UNA SOLA, quella di install.ps1, che e' anche
//  eseguibile da sola per chi preferisce vedere cosa succede. Un motore
//  separato sarebbe una seconda implementazione da tenere allineata, e le due
//  divergerebbero alla prima modifica.
//
//  Non richiede privilegi di amministratore: l'installer ripiega da solo sulla
//  cartella VST3 dell'utente se quella di sistema non e' scrivibile.
// ============================================================================

using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Text;

internal static class Program
{
    private const string PayloadResource = "Payload.zip";
    private const string ProductName = "BreathClick AI Reducer";

    [STAThread]
    private static int Main(string[] args)
    {
        Console.OutputEncoding = Encoding.UTF8;
        Console.Title = ProductName + " - installazione";

        WriteBanner();

        string workDirectory = Path.Combine(
            Path.GetTempPath(),
            "BreathClick-install-" + Guid.NewGuid().ToString("N").Substring(0, 8));

        string zipPath = Path.Combine(workDirectory, "payload.zip");
        string extractPath = Path.Combine(workDirectory, "pacchetto");

        try
        {
            Directory.CreateDirectory(workDirectory);

            // --- estrazione del pacchetto ----------------------------------
            // Due passi distinti: prima si materializza lo ZIP dalla risorsa,
            // poi lo si scompatta. Tenerli separati permette di controllare
            // l'esito di ciascuno; farli in un colpo solo aveva prodotto un
            // controllo su un file che non era ancora stato estratto.
            Console.WriteLine("  Estrazione del pacchetto...");

            if (!ExtractPayload(zipPath))
            {
                return Fail("Il pacchetto incluso nell'eseguibile non e' leggibile.");
            }

            if (!ExpandArchive(zipPath, extractPath))
            {
                return Fail("Non e' stato possibile scompattare il pacchetto.");
            }

            string installScript = Path.Combine(extractPath, "install.ps1");
            if (!File.Exists(installScript))
            {
                return Fail("install.ps1 non trovato nel pacchetto: l'eseguibile e' danneggiato.");
            }

            long size = new FileInfo(zipPath).Length;
            Console.WriteLine("  Pacchetto pronto ({0:N1} MB)", size / 1048576.0);
            Console.WriteLine();

            // --- scelta della cartella -------------------------------------
            List<string> effectiveArgs = AskInstallFolder(args);

            // --- installazione ---------------------------------------------
            int exitCode = RunPowerShell(installScript, effectiveArgs.ToArray());

            Console.WriteLine();
            if (exitCode == 0)
            {
                Console.WriteLine("  Installazione completata.", ConsoleColor.Green);
            }
            else
            {
                Console.WriteLine("  L'installazione e' terminata con codice {0}.", exitCode);
                Console.WriteLine("  Il messaggio sopra indica il problema.");
            }

            Pause();
            return exitCode;
        }
        catch (Exception error)
        {
            return Fail(error.Message);
        }
        finally
        {
            // La cartella temporanea si rimuove sempre: se resta, occupa 60 MB
            // a ogni tentativo e l'utente non sa che puo' cancellarla.
            TryDelete(workDirectory);
        }
    }

    private static void WriteBanner()
    {
        Console.WriteLine();
        Console.WriteLine("  " + ProductName + " 3.0.0");
        Console.WriteLine("  " + new string('=', 54));
        Console.WriteLine();
        Console.WriteLine("  Rimozione automatica di respiri e click dalle tracce vocali.");
        Console.WriteLine("  Installa: editor, strumento da riga di comando, plugin VST3");
        Console.WriteLine("  ed estensione REAPER.");
        Console.WriteLine();
        Console.WriteLine("  Non serve l'amministratore.");
        Console.WriteLine();
    }

    /// <summary>
    /// Estrae il pacchetto incluso nell'eseguibile. Si scrive il file e si
    /// lascia a PowerShell il compito di scompattarlo, cosi' non serve
    /// riferirsi ad assembly di compressione che non tutte le installazioni
    /// di .NET Framework hanno.
    /// </summary>
    private static bool ExtractPayload(string destination)
    {
        Assembly assembly = Assembly.GetExecutingAssembly();
        using (Stream source = assembly.GetManifestResourceStream(PayloadResource))
        {
            if (source == null)
            {
                return false;
            }

            using (FileStream target = File.Create(destination))
            {
                source.CopyTo(target, 81920);
            }
        }
        return true;
    }

    /// <summary>
    /// Chiede dove installare editor e CLI, se l'utente non l'ha gia' indicato.
    ///
    /// La domanda si fa QUI e non in install.ps1: questo processo possiede la
    /// console, mentre uno script avviato da un altro processo con l'input
    /// reindirizzato non vede la domanda e ripiega in silenzio sul default.
    /// </summary>
    private static List<string> AskInstallFolder(string[] args)
    {
        List<string> effective = new List<string>(args);

        bool isUninstall = false;
        bool hasInstallDir = false;
        bool isQuiet = false;

        foreach (string argument in args)
        {
            if (argument.Equals("-Uninstall", StringComparison.OrdinalIgnoreCase)) isUninstall = true;
            if (argument.Equals("-InstallDir", StringComparison.OrdinalIgnoreCase)) hasInstallDir = true;
            if (argument.Equals("-Quick", StringComparison.OrdinalIgnoreCase) ||
                argument.Equals("-DryRun", StringComparison.OrdinalIgnoreCase)) isQuiet = true;
        }

        if (isUninstall || hasInstallDir || isQuiet)
        {
            return effective;
        }

        string defaultFolder = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "Programs", "BreathClick");

        Console.WriteLine("  Dove installare editor e CLI");
        Console.WriteLine("    predefinita: " + defaultFolder);
        Console.Write("  Cartella (INVIO per la predefinita): ");

        string answer = null;
        try
        {
            answer = Console.ReadLine();
        }
        catch
        {
            // Senza console non c'e' nulla da chiedere: si usa la predefinita.
        }

        Console.WriteLine();

        if (!string.IsNullOrWhiteSpace(answer))
        {
            string chosen = answer.Trim().Trim('"');
            effective.Add("-InstallDir");
            effective.Add(chosen);
            Console.WriteLine("  Scelta: " + chosen);
            Console.WriteLine();
        }

        return effective;
    }

    private static int RunPowerShell(string installScript, string[] args)
    {
        StringBuilder command = new StringBuilder();
        command.Append("$ErrorActionPreference='Stop'; ");
        command.Append("& ").Append(Quote(installScript));

        foreach (string argument in args)
        {
            command.Append(' ');

            // I nomi dei parametri e gli switch (-Uninstall, -NoShortcuts) NON
            // vanno fra apici: virgolettati diventerebbero stringhe, e PowerShell
            // proverebbe a legarle posizionalmente invece di riconoscerle come
            // parametri. I valori invece vanno quotati, perche' i percorsi
            // contengono spazi e parentesi.
            if (argument.StartsWith("-"))
            {
                command.Append(argument);
            }
            else
            {
                command.Append(Quote(argument));
            }
        }

        return RunPowerShellCommand(command.ToString());
    }

    /// <summary>
    /// Scompatta il pacchetto. Si appoggia a Expand-Archive invece di usare le
    /// classi di compressione di .NET, che non tutte le installazioni di
    /// .NET Framework espongono allo stesso modo.
    /// </summary>
    private static bool ExpandArchive(string zipPath, string destination)
    {
        StringBuilder command = new StringBuilder();
        command.Append("$ErrorActionPreference='Stop'; ");
        command.Append("Expand-Archive -LiteralPath ").Append(Quote(zipPath));
        command.Append(" -DestinationPath ").Append(Quote(destination)).Append(" -Force");

        return RunPowerShellCommand(command.ToString()) == 0;
    }

    private static int RunPowerShellCommand(string command)
    {
        // -EncodedCommand invece di -Command: il comando viaggia in Base64,
        // cosi' non deve sopravvivere al doppio livello di quoting della riga
        // di comando di Windows e di PowerShell.
        //
        // Con -Command racchiuso fra apici il testo veniva interpretato come
        // stringa letterale: PowerShell lo valutava e lo scartava, senza
        // eseguire nulla e senza segnalare errori.
        byte[] encoded = Encoding.Unicode.GetBytes(command);

        ProcessStartInfo startInfo = new ProcessStartInfo
        {
            FileName = "powershell.exe",
            Arguments = "-NoProfile -ExecutionPolicy Bypass -EncodedCommand " +
                        Convert.ToBase64String(encoded),
            UseShellExecute = false
        };

        using (Process process = Process.Start(startInfo))
        {
            process.WaitForExit();
            return process.ExitCode;
        }
    }

    /// <summary>
    /// Racchiude una stringa fra apici singoli per PowerShell, raddoppiando
    /// quelli interni. I percorsi di Windows contengono spesso spazi e
    /// parentesi, che senza quoting romperebbero il comando.
    /// </summary>
    private static string Quote(string value)
    {
        return "'" + value.Replace("'", "''") + "'";
    }

    private static int Fail(string message)
    {
        Console.WriteLine();
        Console.WriteLine("  ERRORE: " + message, ConsoleColor.Red);
        Pause();
        return 1;
    }

    private static void Pause()
    {
        // Se lanciato da un doppio clic la finestra si chiuderebbe subito e
        // l'utente non farebbe in tempo a leggere l'esito.
        Console.WriteLine();
        Console.Write("  Premi INVIO per chiudere...");
        Console.ReadLine();
    }

    private static void TryDelete(string directory)
    {
        try
        {
            if (Directory.Exists(directory))
            {
                Directory.Delete(directory, true);
            }
        }
        catch
        {
            // Se un file e' ancora bloccato non e' un problema: la cartella e'
            // in %TEMP% e Windows la ripulira'.
        }
    }
}
