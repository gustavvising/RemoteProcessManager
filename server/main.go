package main

import (
	"fmt"
	"log"
	"net/http"

	ws "github.com/gustavvising/RemoteProcessManager/server/internal/websocket"
)

func main() {
	http.HandleFunc("/health", func(w http.ResponseWriter, r *http.Request) {
		fmt.Fprintln(w, "Server running")
	})

	http.HandleFunc("/wss", ws.Handler)

	fmt.Println("Listening on :8080")

	err := http.ListenAndServeTLS(":8080", "certs/server.crt",
		"certs/server.key", nil)
	if err != nil {
		log.Fatal(err)
	}
}
