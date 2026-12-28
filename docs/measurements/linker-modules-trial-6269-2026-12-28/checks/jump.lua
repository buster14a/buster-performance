local file, word = arg[1], arg[2]
vim.cmd('edit ' .. file)
local id = vim.lsp.start({ name = 'clangd', cmd = { 'clangd', '--compile-commands-dir=' .. arg[3], '--background-index', '--log=error' }, root_dir = vim.fn.getcwd() })
vim.lsp.buf_attach_client(0, id)
local text = vim.api.nvim_buf_get_lines(0, 0, -1, false)
local line, column
for i, t in ipairs(text) do
    local c = t:find(word .. '%(')
    if c and t:match('^%s') then line, column = i - 1, c - 1; break end
end
print('at line ' .. (line + 1) .. ': ' .. vim.trim(text[line + 1]))
local params = { textDocument = { uri = vim.uri_from_bufnr(0) }, position = { line = line, character = column } }
local place
for _ = 1, 60 do
    local r = vim.lsp.buf_request_sync(0, 'textDocument/definition', params, 20000)
    for _, x in pairs(r or {}) do
        if x.result and x.result[1] then place = x.result[1].uri:gsub('.*/src/', 'src/') .. ':' .. (x.result[1].range.start.line + 1) end
    end
    if place and place:match('%.c:') then break end
    vim.wait(1000)
end
print('definition: ' .. tostring(place))
local n = 0
for _, x in ipairs(vim.diagnostic.get(0)) do if x.severity == vim.diagnostic.severity.ERROR then n = n + 1 end end
print('errors shown: ' .. n)
vim.cmd('qa!')
