//! MCP transport adapter. SolTrace owns all methods, schemas and scene state.
use rmcp::{
    ErrorData, RoleServer, ServerHandler, ServiceExt,
    model::{
        CallToolRequestParams, CallToolResponse, CallToolResult, ContentBlock, Implementation,
        ListToolsResult, PaginatedRequestParams, ServerCapabilities, ServerConfig, Tool,
        ToolAnnotations,
    },
    service::RequestContext,
    transport::stdio,
};
use serde_json::{Value, json};
use std::{error::Error, time::Duration};
use tokio::io::{AsyncBufReadExt, AsyncRead, AsyncWrite, AsyncWriteExt, BufReader};

type RpcResult<T> = Result<T, Box<dyn Error + Send + Sync>>;

#[derive(Clone)]
struct SolTrace {
    endpoint: String,
    token: String,
}

impl SolTrace {
    async fn rpc(&self, method: &str, params: Value) -> RpcResult<Value> {
        let request = async {
            #[cfg(unix)]
            let stream = tokio::net::UnixStream::connect(&self.endpoint).await?;
            #[cfg(windows)]
            let stream =
                tokio::net::windows::named_pipe::ClientOptions::new().open(&self.endpoint)?;
            self.exchange(stream, method, params).await
        };
        tokio::time::timeout(Duration::from_secs(60), request)
            .await
            .map_err(|_| "Timed out waiting for SolTrace")?
    }

    async fn exchange<S: AsyncRead + AsyncWrite + Unpin>(
        &self,
        stream: S,
        method: &str,
        params: Value,
    ) -> RpcResult<Value> {
        let (read, mut write) = tokio::io::split(stream);
        let mut read = BufReader::new(read);
        for request in [
            json!({"jsonrpc":"2.0","id":1,"method":"rpc.authenticate","params":{"token":self.token}}),
            json!({"jsonrpc":"2.0","id":2,"method":method,"params":params}),
        ] {
            write.write_all(request.to_string().as_bytes()).await?;
            write.write_all(b"\n").await?;
            write.flush().await?;
            let mut line = String::new();
            if read.read_line(&mut line).await? == 0 {
                return Err("SolTrace closed the connection".into());
            }
            let response: Value = serde_json::from_str(&line)?;
            if response.get("id") != request.get("id") {
                return Err("Unexpected JSON-RPC response ID".into());
            }
            if let Some(error) = response.get("error") {
                return Err(error["message"]
                    .as_str()
                    .unwrap_or("SolTrace API error")
                    .to_owned()
                    .into());
            }
            if request["id"] == 2 {
                return response
                    .get("result")
                    .cloned()
                    .ok_or("Missing JSON-RPC result".into());
            }
            if response["result"] != true {
                return Err("Authentication failed".into());
            }
        }
        unreachable!("Both requests are sent in order")
    }
}

impl ServerHandler for SolTrace {
    fn get_info(&self) -> ServerConfig {
        ServerConfig::new(ServerCapabilities::builder().enable_tools().build())
            .with_server_info(Implementation::new("soltrace-mcp", env!("CARGO_PKG_VERSION")))
            .with_instructions("Inspect and edit the active SolTrace scene. Entity IDs are scoped to the active scene or selected simulation result. Use sim_status and flux_get_stats to poll asynchronous work.")
    }

    async fn list_tools(
        &self,
        _request: Option<PaginatedRequestParams>,
        _context: RequestContext<RoleServer>,
    ) -> Result<ListToolsResult, ErrorData> {
        let result = self
            .rpc("api.list", json!({}))
            .await
            .map_err(|error| ErrorData::internal_error(error.to_string(), None))?;
        let entries = result
            .as_array()
            .ok_or_else(|| ErrorData::internal_error("Invalid SolTrace API catalog", None))?;
        let mut tools = Vec::with_capacity(entries.len());
        for entry in entries {
            let name = entry["name"]
                .as_str()
                .ok_or_else(|| ErrorData::internal_error("Missing API name", None))?;
            let schema = entry["inputSchema"]
                .as_object()
                .cloned()
                .ok_or_else(|| ErrorData::internal_error("Missing argument schema", None))?;
            let mut tool = Tool::new(
                name.replace('.', "_"),
                entry["description"].as_str().unwrap_or(name).to_owned(),
                schema,
            );
            tool.annotations = Some(
                ToolAnnotations::new().read_only(entry["readOnly"].as_bool().unwrap_or(false)),
            );
            tools.push(tool);
        }
        Ok(ListToolsResult::with_all_items(tools))
    }

    async fn call_tool(
        &self,
        request: CallToolRequestParams,
        _context: RequestContext<RoleServer>,
    ) -> Result<CallToolResponse, ErrorData> {
        let (namespace, name) = request
            .name
            .split_once('_')
            .ok_or_else(|| ErrorData::invalid_params("Invalid SolTrace tool name", None))?;
        let method = format!("{namespace}.{name}");
        let params = Value::Object(request.arguments.unwrap_or_default());
        let result = match self.rpc(&method, params).await {
            Ok(value) if value.get("error").is_some() => {
                CallToolResult::error(vec![ContentBlock::text(value.to_string())])
            }
            Ok(value) => CallToolResult::success(vec![ContentBlock::text(value.to_string())]),
            Err(error) => CallToolResult::error(vec![ContentBlock::text(error.to_string())]),
        };
        Ok(result.into())
    }
}

#[tokio::main(flavor = "current_thread")]
async fn main() -> RpcResult<()> {
    let endpoint = std::env::args()
        .nth(1)
        .ok_or("Usage: soltrace-mcp ENDPOINT (set SOLTRACE_RPC_TOKEN)")?;
    let token = std::env::var("SOLTRACE_RPC_TOKEN")?;
    let service = SolTrace { endpoint, token }.serve(stdio()).await?;
    service.waiting().await?;
    Ok(())
}
