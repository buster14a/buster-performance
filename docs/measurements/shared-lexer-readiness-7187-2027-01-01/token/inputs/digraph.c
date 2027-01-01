%:define LIMIT 2
int values<:LIMIT:> = <% 3, 5 %>;
int get(void) <% return values<:1:>; %>
