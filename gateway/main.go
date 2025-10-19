package main

import (
	"bytes"
	"io"
	"log"
	"net/http"
	"os"
	"strconv"
	"time"
)

type Request struct {
	TLE struct {
		Title string `json:"title"`
		Line1 string `json:"line1"`
		Line2 string `json:"line2"`
	} `json:"tle"`
	StartEpochMs int64   `json:"start_epoch_ms"`
	DurationS    float64 `json:"duration_s"`
	StepS        float64 `json:"step_s"`
	HFailKm      float64 `json:"h_fail_km"`
}

func proxyPOST(url string, body []byte) ([]byte, int, error) {
	client := &http.Client{Timeout: 120 * time.Second}
	resp, err := client.Post(url, "application/json", bytes.NewReader(body))
	if err != nil {
		return nil, 0, err
	}
	defer resp.Body.Close()
	b, _ := io.ReadAll(resp.Body)
	return b, resp.StatusCode, nil
}

func simulateHandler(w http.ResponseWriter, r *http.Request) {
	body, err := io.ReadAll(r.Body)
	if err != nil {
		http.Error(w, "failed to read request body: "+err.Error(), http.StatusBadRequest)
		return
	}

	// call sat-sim
	satResp, scode, err := proxyPOST("http://sat-sim:8081/simulate", body)
	if err != nil {
		http.Error(w, "sat-sim error: "+err.Error(), http.StatusBadGateway)
		return
	}
	if scode != 200 {
		http.Error(w, "sat-sim returned status "+strconv.Itoa(scode), http.StatusBadGateway)
		return
	}

	magResp, scode2, err := proxyPOST("http://mag-sim:8082/compute", satResp)
	if err != nil {
		http.Error(w, "mag-sim error: "+err.Error(), http.StatusBadGateway)
		return
	}
	if scode2 != 200 {
		http.Error(w, "mag-sim returned status "+strconv.Itoa(scode2), http.StatusBadGateway)
		return
	}

	w.Header().Set("Content-Type", "application/json")
	w.Write(magResp)
}

func health(w http.ResponseWriter, r *http.Request) {
	w.WriteHeader(200)
	w.Write([]byte(`{"status":"ok"}`))
}

func main() {
	http.HandleFunc("/simulate", simulateHandler)
	http.HandleFunc("/health", health)
	port := os.Getenv("PORT")
	if port == "" {
		port = "8080"
	}
	log.Println("gateway listening on", port)
	log.Fatal(http.ListenAndServe(":"+port, nil))
}