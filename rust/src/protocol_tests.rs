use super::*;

#[test]
fn id_locator_preserves_unicode_and_css_string_boundaries() {
    let (strategy, selector) = protocol_locator(&By::id("入力🐱\"\\")).unwrap();
    assert_eq!(strategy, "css selector");
    assert_eq!(selector, "[id=\"入力🐱\\\"\\\\\"]");
    assert!(protocol_locator(&By::id("a\0b")).is_err());
}

#[test]
fn json_budget_counts_nested_values_and_duplicate_members() {
    let input = r#"{"items":[0,1],"items":[]}"#;
    for budget in [4, 5] {
        let mut parser = JsonParser::new(input);
        parser.values_remaining = budget;
        assert_eq!(parser.parse().is_ok(), budget == 5);
    }
    let mut parser = JsonParser::new(r#"{"next":true}"#);
    parser.values_remaining = 1;
    let error = parser.parse().unwrap_err().to_string();
    assert!(error.contains("value count") && error.ends_with("offset=1"));
}

#[test]
fn depth_boundary_applies_to_arrays_and_objects() {
    for (open, close) in [("[", "]"), (r#"{"value":"#, "}")] {
        for depth in [64, 65] {
            let input = format!("{}true{}", open.repeat(depth), close.repeat(depth));
            assert_eq!(JsonParser::new(&input).parse().is_ok(), depth == 64);
        }
    }
}

#[test]
fn fixed_length_chunked_and_close_delimited_responses() {
    for raw in [
        &b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok"[..],
        b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n1;ext=test\r\no\r\n1\r\nk\r\n0\r\nX-Trailer: yes\r\n\r\n",
        b"HTTP/1.0 200 OK\r\n\r\nok",
        b"HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok",
    ] {
        let response = read_http_response(raw).unwrap();
        assert_eq!(response.status, 200);
        assert_eq!(response.body, "ok");
    }
    assert!(
        read_http_response(&b"HTTP/1.1 204 No Content\r\n\r\n"[..])
            .unwrap()
            .body
            .is_empty()
    );
}

#[test]
fn truncated_or_ambiguous_framing_reports_an_error() {
    for raw in [
        &b"HTTP/1.1 200 OK\r\nContent-Length: 3\r\n\r\nok"[..],
        b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Length: 3\r\n\r\nok",
        b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\nContent-Length: 0\r\n\r\n",
        b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n2\r\nok\r\n",
    ] {
        assert!(read_http_response(raw).is_err());
    }
}

#[test]
fn framed_response_finishes_while_socket_remains_open() {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let port = listener.local_addr().unwrap().port();
    let (finished, wait) = std::sync::mpsc::channel();
    let server = thread::spawn(move || {
        let (mut socket, _) = listener.accept().unwrap();
        socket
            .write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok")
            .unwrap();
        // The client tells us it has parsed the response before the connection closes.
        wait.recv_timeout(Duration::from_secs(3)).unwrap();
    });
    let logger = Logger::new(&DebugOptions::default()).unwrap();
    let http = HttpClient::new(
        "127.0.0.1".into(),
        port,
        Duration::from_secs(2),
        logger,
        None,
    );
    assert_eq!(http.request("GET", "/status", "", None).unwrap().body, "ok");
    finished.send(()).unwrap();
    server.join().unwrap();
}

#[test]
fn startup_deadline_limits_an_idle_read() {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let port = listener.local_addr().unwrap().port();
    let config = WebDriverConfig {
        service: ServiceOptions {
            auto_start: false,
            port: Some(port),
            startup_timeout: Duration::from_millis(150),
            ..ServiceOptions::default()
        },
        http_timeout: Duration::from_secs(4),
        ..WebDriverConfig::default()
    };
    let started = Instant::now();
    let result = WebDriver::new(config);
    assert!(started.elapsed() < Duration::from_secs(3));
    assert!(result.unwrap_err().to_string().contains("Timed out waiting"));
}

#[test]
fn readiness_requires_the_w3c_boolean_value() {
    for (body, ready) in [
        (r#"{"value":{"ready":true}}"#, true),
        (r#"{"value":{"ready":false}}"#, false),
        (r#"{"value":{"ready":"true"}}"#, false),
        (r#"{"value":{}}"#, false),
    ] {
        assert_eq!(
            HttpResponse {
                status: 200,
                body: body.into()
            }
            .is_ready(),
            ready
        );
    }
}
