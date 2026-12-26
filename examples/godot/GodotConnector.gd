extends Node
## Componente client per collegare Godot 4 a DavideScript.
## Aggiungilo a un nodo del progetto oppure registralo come Autoload.

@export var host: String = "127.0.0.1"
@export_range(1, 65535) var port: int = 4242

var peer := StreamPeerTCP.new()
var connected_reported := false
var hello_sent := false
var receive_buffer := ""

func _ready() -> void:
    var error := peer.connect_to_host(host, port)
    if error != OK:
        push_error("DavideScript: impossibile avviare la connessione TCP: %s" % error)

func _process(_delta: float) -> void:
    peer.poll()

    var status := peer.get_status()
    if status == StreamPeerTCP.STATUS_CONNECTED:
        if not connected_reported:
            connected_reported = true
            print("DavideScript: connesso a %s:%d" % [host, port])

        if not hello_sent:
            send_message("CIAO_DA_GODOT")
            hello_sent = true

        var available := peer.get_available_bytes()
        if available > 0:
            receive_buffer += peer.get_utf8_string(available)
            _process_messages()
    elif status == StreamPeerTCP.STATUS_ERROR:
        push_error("DavideScript: errore nella connessione TCP.")

func _process_messages() -> void:
    while receive_buffer.contains("\n"):
        var split_at := receive_buffer.find("\n")
        var message := receive_buffer.substr(0, split_at).trim_suffix("\r")
        receive_buffer = receive_buffer.substr(split_at + 1)
        _on_davidescript_message(message)

func _on_davidescript_message(message: String) -> void:
    print("Messaggio da DavideScript: ", message)
    # Qui potrai instradare i messaggi verso nodi e scene del gioco.

func send_message(message: String) -> void:
    if peer.get_status() != StreamPeerTCP.STATUS_CONNECTED:
        push_warning("DavideScript: non connesso.")
        return
    if message.contains("\n"):
        push_warning("DavideScript: un messaggio non può contenere newline.")
        return
    var error := peer.put_data((message + "\n").to_utf8_buffer())
    if error != OK:
        push_error("DavideScript: invio del messaggio non riuscito.")

func _exit_tree() -> void:
    peer.disconnect_from_host()
