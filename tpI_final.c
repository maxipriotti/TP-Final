//https://github.com/maxipriotti/TP-Final.git
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>

struct memory {
	char *response;
	size_t size;
};

static size_t cb(char *data, size_t size, size_t nmemb, void *clientp)
{
	size_t realsize = nmemb;
	struct memory *mem = clientp;
	
	char *ptr = realloc(mem->response, mem->size + realsize + 1);
	if (!ptr)
		return 0;  /* out of memory */
	
	mem->response = ptr;
	memcpy(&(mem->response[mem->size]), data, realsize);
	mem->size += realsize;
	mem->response[mem->size] = 0;
	
	return realsize;
}

void guardar_en_log(const char *nombre, const char *mensaje) {
	FILE *log = fopen("chat_log.txt", "a");  // "a" -> append (agregar)
	if (!log) {
		printf("No se pudo abrir chat_log.txt\n");
		return;
	}
	
	// Obtener fecha y hora actual
	time_t ahora = time(NULL);
	struct tm *t = localtime(&ahora);
	
	// Guardar: [AAAA-MM-DD HH:MM:SS] nombre - mensaje
	fprintf(log, "[%04d-%02d-%02d %02d:%02d:%02d] %s - %s\n",
			t->tm_year + 1900,
			t->tm_mon + 1,
			t->tm_mday,
			t->tm_hour,
			t->tm_min,
			t->tm_sec,
			nombre,
			mensaje);
	
	fclose(log);
}

int main(void)
{
	char token[150];
	long offset = 0;
	char api_url[600];
	char usuario[64] = "";
	int update_id;
	char chat_id[11];
	char mensaje[500] = "";
	bool nuevo_msj;
	
	
	CURLcode res;
	CURL *curl = curl_easy_init();
	
	FILE *archivo = fopen("token.txt", "r");
	if (archivo == NULL) {
		printf("No se pudo abrir el archivo\n");
		return 1;
	}
	
	fscanf (archivo,"%s",token);
	
	fclose(archivo);
	
	
	while (1) {
		mensaje[0] = '\0';
		usuario[0] = '\0';
		struct memory chunk = {0}; // para reiniciar la rta
		
		if (curl) {
			sprintf(api_url, "https://api.telegram.org/bot%s/getUpdates?offset=%ld", token, offset);
			
			curl_easy_setopt(curl, CURLOPT_URL, api_url);
			curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
			curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
			curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
			curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
			
			res = curl_easy_perform(curl);
			
			if (res != 0)
				printf("Error Codigo: %d\n", res);
			
			printf("%s\n", chunk.response);
			
			// buscar update_id
			char *ptr = strstr(chunk.response, "\"update_id\":");
			if (ptr) {
				sscanf(ptr, "\"update_id\":%d", &update_id);
				offset = update_id + 1;
				nuevo_msj = 1;
			} else {
				printf("No hay mensajes nuevos\n");
				nuevo_msj = 0;
			}
			
			// buscar chat_id
			ptr = strstr(chunk.response, "\"chat\":{\"id\":");
			if (ptr) {
				sscanf(ptr, "\"chat\":{\"id\":%s", chat_id);
			}
			
			// buscar nombre
			ptr = strstr(chunk.response, "\"first_name\":\"");
			if (ptr) {
				sscanf(ptr, "\"first_name\":\"%[^\"]s\"", usuario);
			}
			
			// buscar texto del mensaje
			ptr = strstr(chunk.response, "\"text\":\"");
			if (ptr) {
				sscanf(ptr, "\"text\":\"%[^\"]s\"", mensaje);
				printf("Se recibio mensaje: %s\n", mensaje);
			}
			
			if (nuevo_msj)
				guardar_en_log( usuario, mensaje);
			
			if (strstr(mensaje, "hola") != NULL || strstr(mensaje, "Hola") != NULL) {
				sprintf(api_url, "https://api.telegram.org/bot%s/sendMessage?chat_id=%s&text=Hola%%20%s", token, chat_id, usuario);
				
				curl_easy_setopt(curl, CURLOPT_URL, api_url);
				res = curl_easy_perform(curl);
				
				if (res != 0)
					printf("Error Codigo: %d\n", res);
				else{
					printf ("se respondio Hola %s\n", usuario);
					char temp[50];
					char bot[50] = "Bot";
					sprintf (temp, "Hola %s", usuario); 
				guardar_en_log( bot , temp );
				}
			}
			
			if (strstr(mensaje, "chau") != NULL || strstr(mensaje, "Chau") != NULL) {
				sprintf(api_url, "https://api.telegram.org/bot%s/sendMessage?chat_id=%s&text=Chau%%20%s", token, chat_id, usuario);
				
				curl_easy_setopt(curl, CURLOPT_URL, api_url);
				res = curl_easy_perform(curl);
				
				if (res != 0)
					printf("Error Codigo: %d\n", res);
				else{
					printf ("se respondio Chau %s\n", usuario);
					char temp[50];
					char bot[50] = "Bot";
					sprintf (temp, "Chau %s", usuario); 
					guardar_en_log( bot , temp );
				}
			}
			
			free(chunk.response);
			printf("_________________________________________\n\n");
		}
		
		sleep(2);
	}
	
	curl_easy_cleanup(curl);
	return 0;
}
