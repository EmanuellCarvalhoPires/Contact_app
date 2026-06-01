#ifndef MODEL_H
#define MODEL_H

 
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "contact_types.h"
 
typedef struct contact_engine {
    contact_t *data;
    unsigned int next_id;
} contact_engine_t;
 
typedef struct {
    contact_engine_t *engine;
    int total_count;
    int contact_pointer;
} contact_model_t;
 
contact_engine_t* Model_Initialize(contact_model_t *model) {
    if (!model) return NULL;
    contact_engine_t *env = malloc(sizeof(contact_engine_t));
    if (env == NULL) return NULL;
    env->data = malloc(sizeof(contact_t) * STATIC_VECTOR_CAPACITY);
    if (env->data == NULL) {
        free(env);
        return NULL;
    }
    memset(env->data, 0, sizeof(contact_t) * STATIC_VECTOR_CAPACITY);
    env->next_id = 1;
    model->engine = env;
    model->total_count = 0;
    model->contact_pointer = 0;
    return env;
}
 
void Model_Destroy(contact_model_t *model) {
    if (model && model->engine) {
        if (model->engine->data) {
            free(model->engine->data);
            model->engine->data = NULL;
        }
        free(model->engine);
        model->engine = NULL;
        model->total_count = 0;
        model->contact_pointer = 0;
    }
}
 


bool Model_SaveToJson(const contact_model_t *model, const char *filename) {
    if (!model || !model->engine || !model->engine->data || !filename) {
        return false;
    }
    FILE *f = fopen(filename, "w");
    if (!f) {
        fprintf(stderr, "[Erro] Não foi possível abrir '%s' para escrita.\n", filename);
        return false;
    }
    fprintf(f, "{\n  \"version\": \"1.0\",\n  \"total_records\": %d,\n  \"contacts\": [\n",
            model->total_count);
    for (int i = 0; i < model->total_count; i++) {
        contact_t *c = &model->engine->data[i];
        fprintf(f, "    {\n");
        fprintf(f, "      \"id\": %d,\n", c->id);
        fprintf(f, "      \"nome\": \"%s\",\n", c->nome);
        fprintf(f, "      \"sobrenome\": \"%s\",\n", c->sobrenome);
        fprintf(f, "      \"cargo\": \"%s\",\n", c->cargo);
        fprintf(f, "      \"telefone\": \"%s\",\n", c->telefone);
        fprintf(f, "      \"telefone2\": \"%s\",\n", c->telefone2);
        fprintf(f, "      \"celular\": \"%s\",\n", c->celular);
        fprintf(f, "      \"email\": \"%s\",\n", c->email);
        fprintf(f, "      \"instagram\": \"%s\",\n", c->instagram);
        fprintf(f, "      \"url\": \"%s\",\n", c->url);
        fprintf(f, "      \"address1\": {\n");
        fprintf(f, "        \"street\": \"%s\",\n", c->address1.street);
        fprintf(f, "        \"neighborhood\": \"%s\",\n", c->address1.neighborhood);
        fprintf(f, "        \"city\": \"%s\",\n", c->address1.city);
        fprintf(f, "        \"state\": \"%s\",\n", c->address1.state);
        fprintf(f, "        \"country\": \"%s\",\n", c->address1.country);
        fprintf(f, "        \"zip_code\": \"%s\"\n", c->address1.zip_code);
        fprintf(f, "      },\n");
        fprintf(f, "      \"address2\": {\n");
        fprintf(f, "        \"street\": \"%s\",\n", c->address2.street);
        fprintf(f, "        \"neighborhood\": \"%s\",\n", c->address2.neighborhood);
        fprintf(f, "        \"city\": \"%s\",\n", c->address2.city);
        fprintf(f, "        \"state\": \"%s\",\n", c->address2.state);
        fprintf(f, "        \"country\": \"%s\",\n", c->address2.country);
        fprintf(f, "        \"zip_code\": \"%s\"\n", c->address2.zip_code);
        fprintf(f, "      }\n");
        fprintf(f, "    }%s\n", (i == model->total_count - 1) ? "" : ",");
    }
    fprintf(f, "  ]\n}\n");
    fclose(f);
    printf("[Info] %d contatos salvos em '%s'.\n", model->total_count, filename);
    return true;
}


static void Helper_CleanJsonStr(char *dest, const char *src, size_t max_len) {
    if (!dest || !src || max_len == 0) {
        if (dest && max_len > 0) {
            dest[0] = '\0';
        }
        return;
    }
    size_t i = 0, j = 0;
    while (src[i] != '\0' && j < max_len - 1) {
        char c = src[i];
        if (c != '"' && c != '\\' && c != ',' && c != '\n' && c != '\r') {
            dest[j++] = c;
        }
        i++;
    }
    dest[j] = '\0';
}

static bool Helper_IsContactObjectStart(const char *line) {
    if (!line) return false;
    const char *brace = strchr(line, '{');
    if (!brace) return false;
    return strstr(line, "\"version\"") == NULL && 
           strstr(line, "\"address1\"") == NULL &&
           strstr(line, "\"address2\"") == NULL;
}

static bool Helper_IsAddressBlockStart(const char *line, int *address) {
    if (!line || !address) return false;
    if (strstr(line, "\"address1\"")) {
        *address = 1;
        return true;
    }
    if (strstr(line, "\"address2\"")) {
        *address = 2;
        return true;
    }
    return false;
}

static unsigned int Helper_FindMaxId(const contact_model_t *model) {
    if (!model || model->total_count == 0) return 0;
    unsigned int max_id = 0;
    for (int i = 0; i < model->total_count; i++) {
        unsigned int current_id = (unsigned int)model->engine->data[i].id;
        if (current_id > max_id) {
            max_id = current_id;
        }
    }
    return max_id;
}

bool Model_LoadFromJson(contact_model_t *model, const char *filename) {
    if (!model || !model->engine || !model->engine->data || !filename) {
        fprintf(stderr, "[Erro] Model_LoadFromJson: parametros inválidos\n");
        return false;
    }
    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "[Aviso] Banco de dados '%s' não localizado. "
                "Iniciando base em branco.\n", filename);
        return false;
    }
    model->total_count = 0;
    model->contact_pointer = 0;
    char linha[256];
    contact_t temp_contact;
    memset(&temp_contact, 0, sizeof(contact_t));
    bool dentro_do_contato = false;
    int endereco_atual = 0;
    while (fgets(linha, sizeof(linha), f) &&
           model->total_count < STATIC_VECTOR_CAPACITY) {
        if (Helper_IsContactObjectStart(linha)) {
            dentro_do_contato = true;
            endereco_atual = 0;
            memset(&temp_contact, 0, sizeof(contact_t));
            continue;
        }
        int address_num = 0;
        if (Helper_IsAddressBlockStart(linha, &address_num)) {
            endereco_atual = address_num;
            continue;
        }
        if (strchr(linha, '}')) {
            if (endereco_atual > 0) {
                endereco_atual = 0;
                continue;
            }
            if (dentro_do_contato) {
                if (model->total_count < STATIC_VECTOR_CAPACITY) {
                    contact_t *dest = &model->engine->data[model->total_count];
                    memcpy(dest, &temp_contact, sizeof(contact_t));
                    model->total_count++;
                }
                dentro_do_contato = false;
            }
            continue;
        }
        if (dentro_do_contato) {
            char chave[64], valor[128];
            int sscanf_result = 0;
            sscanf_result = sscanf(linha, " \"%63[^\"]\": \"%127[^\"]\"",
                                   chave, valor);
            if (sscanf_result != 2) {
                sscanf_result = sscanf(linha, " \"%63[^\"]\": %127s",
                                       chave, valor);
            }
            if (sscanf_result == 2) {
                if (endereco_atual == 1) {
                    if (strcmp(chave, "street") == 0) {
                        Helper_CleanJsonStr(temp_contact.address1.street, valor, MAX_STREET_LEN);
                    }
                    else if (strcmp(chave, "neighborhood") == 0) {
                        Helper_CleanJsonStr(temp_contact.address1.neighborhood, valor, MAX_NEIGHBORHOOD_LEN);
                    }
                    else if (strcmp(chave, "city") == 0) {
                        Helper_CleanJsonStr(temp_contact.address1.city, valor, MAX_CITY_LEN);
                    }
                    else if (strcmp(chave, "state") == 0) {
                        Helper_CleanJsonStr(temp_contact.address1.state, valor, MAX_STATE_LEN);
                    }
                    else if (strcmp(chave, "country") == 0) {
                        Helper_CleanJsonStr(temp_contact.address1.country, valor, MAX_COUNTRY_LEN);
                    }
                    else if (strcmp(chave, "zip_code") == 0) {
                        Helper_CleanJsonStr(temp_contact.address1.zip_code, valor, MAX_ZIP_LEN);
                    }
                }
                else if (endereco_atual == 2) {
                    if (strcmp(chave, "street") == 0) {
                        Helper_CleanJsonStr(temp_contact.address2.street, valor, MAX_STREET_LEN);
                    }
                    else if (strcmp(chave, "neighborhood") == 0) {
                        Helper_CleanJsonStr(temp_contact.address2.neighborhood, valor, MAX_NEIGHBORHOOD_LEN);
                    }
                    else if (strcmp(chave, "city") == 0) {
                        Helper_CleanJsonStr(temp_contact.address2.city, valor, MAX_CITY_LEN);
                    }
                    else if (strcmp(chave, "state") == 0) {
                        Helper_CleanJsonStr(temp_contact.address2.state, valor, MAX_STATE_LEN);
                    }
                    else if (strcmp(chave, "country") == 0) {
                        Helper_CleanJsonStr(temp_contact.address2.country, valor, MAX_COUNTRY_LEN);
                    }
                    else if (strcmp(chave, "zip_code") == 0) {
                        Helper_CleanJsonStr(temp_contact.address2.zip_code, valor, MAX_ZIP_LEN);
                    }
                }
                else if (endereco_atual == 0) {
                    if (strcmp(chave, "id") == 0) {
                        temp_contact.id = atoi(valor);
                    }
                    else if (strcmp(chave, "nome") == 0) {
                        Helper_CleanJsonStr(temp_contact.nome, valor, MAX_NAME_LEN);
                    }
                    else if (strcmp(chave, "sobrenome") == 0) {
                        Helper_CleanJsonStr(temp_contact.sobrenome, valor, MAX_NAME_LEN);
                    }
                    else if (strcmp(chave, "cargo") == 0) {
                        Helper_CleanJsonStr(temp_contact.cargo, valor, MAX_JOB_LEN);
                    }
                    else if (strcmp(chave, "telefone") == 0) {
                        Helper_CleanJsonStr(temp_contact.telefone, valor, MAX_PHONE_LEN);
                    }
                    else if (strcmp(chave, "telefone2") == 0) {
                        Helper_CleanJsonStr(temp_contact.telefone2, valor, MAX_PHONE_LEN);
                    }
                    else if (strcmp(chave, "celular") == 0) {
                        Helper_CleanJsonStr(temp_contact.celular, valor, MAX_PHONE_LEN);
                    }
                    else if (strcmp(chave, "email") == 0) {
                        Helper_CleanJsonStr(temp_contact.email, valor, MAX_EMAIL_LEN);
                    }
                    else if (strcmp(chave, "instagram") == 0) {
                        Helper_CleanJsonStr(temp_contact.instagram, valor, MAX_SOCIAL_LEN);
                    }
                    else if (strcmp(chave, "url") == 0) {
                        Helper_CleanJsonStr(temp_contact.url, valor, MAX_URL_LEN);
                    }
                }
            }
        }
    }
    fclose(f);
    if (model->total_count == 0) {
        fprintf(stderr, "[Aviso] Nenhum contato válido encontrado em '%s'\n", filename);
        return false;
    }
    unsigned int max_id = Helper_FindMaxId(model);
    if (max_id > 0) {
        model->engine->next_id = max_id + 1;
    }
    fprintf(stdout, "[Info] %d contatos carregados com sucesso de '%s'\n",
            model->total_count, filename);
    return true;
};

bool Model_AddContact(contact_model_t *model, const contact_t *new_contact) {
    if (!model || !model->engine || !model->engine->data || !new_contact) {
        return false;
    }
    if (model->total_count >= STATIC_VECTOR_CAPACITY) {
        fprintf(stderr, "[Erro] Capacidade máxima de contatos (%d) atingida.\n", 
                STATIC_VECTOR_CAPACITY);
        return false;
    }
    contact_t temp_contact;
    memcpy(&temp_contact, new_contact, sizeof(contact_t));
    if (temp_contact.id <= 0) {
        temp_contact.id = (int)model->engine->next_id;
        model->engine->next_id++;
    } else {
        if ((unsigned int)temp_contact.id >= model->engine->next_id) {
            model->engine->next_id = temp_contact.id + 1;
        }
    }
    memcpy(&model->engine->data[model->total_count], &temp_contact, sizeof(contact_t));
    model->total_count++;
    return true;
}
 
contact_t* Model_GetContactById(const contact_model_t *model, unsigned int id) {
    if (!model || !model->engine || !model->engine->data) {
        return NULL;
    }
    for (int i = 0; i < model->total_count; i++) {
        if ((unsigned int)model->engine->data[i].id == id) {
            return &model->engine->data[i];
        }
    }
    return NULL;
}
 
bool Model_UpdateContact(contact_model_t *model, unsigned int id, const contact_t *updated_data) {
    if (!model || !updated_data) {
        return false;
    }
    contact_t *contact = Model_GetContactById(model, id);
    if (!contact) {
        fprintf(stderr, "[Aviso] Contato com ID %u não encontrado.\n", id);
        return false;
    }
    int original_id = contact->id;
    memcpy(contact, updated_data, sizeof(contact_t));
    contact->id = original_id;
    return true;
}
 
bool Model_RemoveContact(contact_model_t *model, unsigned int id) {
    if (!model || !model->engine || !model->engine->data) {
        return false;
    }
    int index = -1;
    for (int i = 0; i < model->total_count; i++) {
        if ((unsigned int)model->engine->data[i].id == id) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        fprintf(stderr, "[Aviso] Contato com ID %u não encontrado para remoção.\n", id);
        return false;
    }
    for (int i = index; i < model->total_count - 1; i++) {
        memcpy(&model->engine->data[i], 
&model->engine->data[i + 1], 
               sizeof(contact_t));
    }
    memset(&model->engine->data[model->total_count - 1], 0, sizeof(contact_t));
    model->total_count--;
    if (model->contact_pointer >= model->total_count) {
        model->contact_pointer = 0;
    }
    return true;
}

void Model_ApplyFilter(contact_model_t *model, const char *search_query){
    if (!model || !search_query) {
        return;
    }
}

#endif /* MODEL_H */
