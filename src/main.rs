
use std::io::{self, BufRead, BufReader, Write};
use std::net::TcpStream;
use std::thread;

// Read messages from the server
fn receive_messages(stream: TcpStream) {
    let mut reader = BufReader::new(stream);

    loop {
        let mut response = String::new();

        match reader.read_line(&mut response) {
            Ok(0) => {
                println!("\nDisconnected from server.");
                break;
            }

            Ok(_) => {
                // Remove CRLF before displaying
                let message = response.trim_end_matches(&['\r', '\n'][..]);

                // Display server response
                println!("\n{}", message);
            }

            Err(error) => {
                eprintln!("Error receiving message: {}", error);
                break;
            }
        }
    }
}

fn main() -> io::Result<()> {
    // Connect to the chatroom server
    let mut stream = TcpStream::connect("127.0.0.1:3500")?;

    println!("Connected to chatroom server!");
    println!("Commands:");
    println!("  JOIN <username>");
    println!("  PUBLIC <message>");
    println!("  PRIVATE <username> <message>");
    println!("  EXIT");
    println!();

    // Clone connection for receiving messages
    let reader_stream = stream.try_clone()?;

    // Separate thread to receive server messages
    let receiver = thread::spawn(move || {
        receive_messages(reader_stream);
    });

    // Read user input from terminal
    let stdin = io::stdin();

    loop {
        let mut input = String::new();

        // Read command from user
        stdin.read_line(&mut input)?;

        // Remove local newline
        let command = input.trim_end_matches(&['\r', '\n'][..]);

        if command.is_empty() {
            continue;
        }

        // Add CRLF required by protocol
        let message = format!("{}\r\n", command);

        // Send command to server
        if let Err(error) = stream.write_all(message.as_bytes()) {
            eprintln!("Error sending message: {}", error);
            break;
        }

        // Exit command
        if command == "EXIT" {
            println!("Leaving chatroom...");
            break;
        }
    }

    // Close the writing side of the connection
    stream.shutdown(std::net::Shutdown::Write)?;

    // Wait for receiver thread to finish
    if let Err(error) = receiver.join() {
        eprintln!("Receiver thread error: {:?}", error);
    }

    Ok(())
}
