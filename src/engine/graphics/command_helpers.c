/*
 * command_helpers: the eight renderer commands of the draw command dispatcher.
 *
 * render_command_draw_staged (draw_command.c) picks one of these by a model's kind: each runs one
 * of the renderer's two model set-ups (shape_draw_tree_blended or shape_draw_tree_with_motion) with one of four
 * per-node callbacks installed.
 */

extern void chunk_cpu_draw_model_lit_bank1(void);
extern void chunk_cpu_draw_model_effect(void);
extern void chunk_cpu_draw_model_plain(void);
extern void chunk_cpu_draw_model_lit_bank2(void);
extern void shape_draw_tree_with_motion(void *object, void *input, void *resource, void (*callback)(void), float scale);
extern void shape_draw_tree_blended(void *object, void *input, void *resource, void (*callback)(void), float scale);

void command_setup_9b94_with_8ab48(void *object, void *input, void *resource, float scale);
void command_setup_9338_with_8ab48(void *object, void *input, void *resource, float scale);
void command_setup_9b94_with_87c14(void *object, void *input, void *resource, float scale);
void command_setup_9338_with_87c14(void *object, void *input, void *resource, float scale);
void command_setup_9b94_with_873bc(void *object, void *input, void *resource, float scale);
void command_setup_9338_with_873bc(void *object, void *input, void *resource, float scale);
void command_setup_9b94_with_890a4(void *object, void *input, void *resource, float scale);
void command_setup_9338_with_890a4(void *object, void *input, void *resource, float scale);

/* --- 0x80007280: run the shape_draw_tree_blended set-up with the callback chunk_cpu_draw_model_lit_bank2 --- */

void command_setup_9b94_with_8ab48(void *object, void *input, void *resource, float scale) {
    shape_draw_tree_blended(object, input, resource, chunk_cpu_draw_model_lit_bank2, scale);
}

/* --- 0x800072A8: run the shape_draw_tree_with_motion set-up with the callback chunk_cpu_draw_model_lit_bank2 --- */

/* Renderer command helper for render_command_draw_staged: runs the shape_draw_tree_with_motion setup with
   chunk_cpu_draw_model_lit_bank2 installed as the callback. */
void command_setup_9338_with_8ab48(void *object, void *input, void *resource, float scale) {
    shape_draw_tree_with_motion(object, input, resource, chunk_cpu_draw_model_lit_bank2, scale);
}

/* --- 0x800072D0: run the shape_draw_tree_blended set-up with the callback chunk_cpu_draw_model_effect --- */

/* Renderer command helper for render_command_draw_staged: runs the shape_draw_tree_blended setup with
   chunk_cpu_draw_model_effect installed as the callback. */
void command_setup_9b94_with_87c14(void *object, void *input, void *resource, float scale) {
    shape_draw_tree_blended(object, input, resource, chunk_cpu_draw_model_effect, scale);
}

/* --- 0x800072F8: run the shape_draw_tree_with_motion set-up with the callback chunk_cpu_draw_model_effect --- */

/* Renderer command helper for render_command_draw_staged: runs the shape_draw_tree_with_motion setup with
   chunk_cpu_draw_model_effect installed as the callback. */
void command_setup_9338_with_87c14(void *object, void *input, void *resource, float scale) {
    shape_draw_tree_with_motion(object, input, resource, chunk_cpu_draw_model_effect, scale);
}

/* --- 0x80007320: run the shape_draw_tree_blended set-up with the callback chunk_cpu_draw_model_lit_bank1 --- */

/* Renderer command helper for render_command_draw_staged: runs the shape_draw_tree_blended setup with
   chunk_cpu_draw_model_lit_bank1 installed as the callback. */
void command_setup_9b94_with_873bc(void *object, void *input, void *resource, float scale) {
    shape_draw_tree_blended(object, input, resource, chunk_cpu_draw_model_lit_bank1, scale);
}

/* --- 0x80007348: run the shape_draw_tree_with_motion set-up with the callback chunk_cpu_draw_model_lit_bank1 --- */

/* Renderer command helper for render_command_draw_staged: runs the shape_draw_tree_with_motion setup with
   chunk_cpu_draw_model_lit_bank1 installed as the callback. */
void command_setup_9338_with_873bc(void *object, void *input, void *resource, float scale) {
    shape_draw_tree_with_motion(object, input, resource, chunk_cpu_draw_model_lit_bank1, scale);
}

/* --- 0x80007370: run the shape_draw_tree_blended set-up with the callback chunk_cpu_draw_model_plain --- */

/* Renderer command helper for render_command_draw_staged: runs the shape_draw_tree_blended setup with
   chunk_cpu_draw_model_plain installed as the callback. */
void command_setup_9b94_with_890a4(void *object, void *input, void *resource, float scale) {
    shape_draw_tree_blended(object, input, resource, chunk_cpu_draw_model_plain, scale);
}

/* --- 0x80007398: run the shape_draw_tree_with_motion set-up with the callback chunk_cpu_draw_model_plain --- */

/* Renderer command helper for render_command_draw_staged: runs the shape_draw_tree_with_motion setup with
   chunk_cpu_draw_model_plain installed as the callback. */
void command_setup_9338_with_890a4(void *object, void *input, void *resource, float scale) {
    shape_draw_tree_with_motion(object, input, resource, chunk_cpu_draw_model_plain, scale);
}
